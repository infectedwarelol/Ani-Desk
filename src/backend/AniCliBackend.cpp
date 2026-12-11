#include "backend/AniCliBackend.h"

#include "backend/MpvIpcWatcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <utility>

namespace
{
constexpr int SearchTimeoutMilliseconds = 40000;
constexpr int EpisodesTimeoutMilliseconds = 40000;
constexpr int PlayerSocketTimeoutMilliseconds = 60000;
constexpr int SocketPollIntervalMilliseconds = 250;
constexpr int PlayerExitCodeQuit = 4;

const QString aniCliName = QStringLiteral("ani-cli");
const QString selectAnimePrompt = QStringLiteral("Select anime");
const QString selectEpisodePrompt = QStringLiteral("Select episode");
const QRegularExpression whitespacePattern(QStringLiteral("\\s"));
const QRegularExpression missingProgramPattern(QStringLiteral("Program .+ not found|No player found"));

const QStringList networkMarkers{
    QStringLiteral("Connection error"),
    QStringLiteral("Blocked by cloudflare"),
    QStringLiteral("Request failed"),
};

const QStringList parseFailureMarkers{
    QStringLiteral("No sources found"),
    QStringLiteral("Episode not released"),
    QStringLiteral("Invalid episode"),
};

AniCliError makeError(const QString &kind, const QString &title, const QString &message, const QString &standardError = QString())
{
    return AniCliError{kind, title, message, standardError};
}

QString firstLine(const QString &text)
{
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            return trimmed;
        }
    }
    return QString();
}

AniCliError classifyFailure(const ProcessRunner::Outcome &outcome)
{
    if (outcome.startFailed) {
        return makeError(QStringLiteral("missingBinary"), QStringLiteral("ani-cli could not start"), outcome.startErrorText);
    }
    if (outcome.timedOut) {
        return makeError(QStringLiteral("timeout"), QStringLiteral("Timed out"), QStringLiteral("ani-cli did not respond in time."), outcome.standardError);
    }

    const QString detail = firstLine(outcome.standardError);
    if (missingProgramPattern.match(outcome.standardError).hasMatch()) {
        return makeError(QStringLiteral("missingDependency"), QStringLiteral("Missing dependency"), detail, outcome.standardError);
    }
    if (outcome.standardError.contains(QLatin1String("No results found"))) {
        return makeError(QStringLiteral("noResults"), QStringLiteral("No results"), detail, outcome.standardError);
    }
    for (const QString &marker : networkMarkers) {
        if (outcome.standardError.contains(marker)) {
            return makeError(QStringLiteral("network"), QStringLiteral("Network error"), detail, outcome.standardError);
        }
    }
    for (const QString &marker : parseFailureMarkers) {
        if (outcome.standardError.contains(marker)) {
            return makeError(QStringLiteral("parseFailure"), QStringLiteral("Stream unavailable"), detail, outcome.standardError);
        }
    }

    const QString message = detail.isEmpty()
        ? QStringLiteral("ani-cli exited with code %1.").arg(outcome.exitCode)
        : detail;
    return makeError(QStringLiteral("unknown"), QStringLiteral("Something went wrong"), message, outcome.standardError);
}

QStringList readCaptureLines(const QString &capturePath)
{
    QFile file(capturePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringList();
    }
    const QString content = QString::fromUtf8(file.readAll());
    file.close();
    QFile::remove(capturePath);
    return content.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

QList<SearchEntry> parseSearchEntries(const QStringList &lines)
{
    QList<SearchEntry> entries;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const qsizetype separator = trimmed.indexOf(QLatin1Char(' '));
        if (separator <= 0) {
            continue;
        }
        bool numberParsed = false;
        const int index = trimmed.left(separator).toInt(&numberParsed);
        const QString title = trimmed.mid(separator + 1).trimmed();
        if (!numberParsed || title.isEmpty()) {
            continue;
        }
        entries.append(SearchEntry{index, title});
    }
    return entries;
}

QStringList parseEpisodeNumbers(const QStringList &lines)
{
    QStringList episodes;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const qsizetype separator = trimmed.indexOf(whitespacePattern);
        const QString episode = separator < 0 ? trimmed : trimmed.left(separator);
        if (!episode.isEmpty()) {
            episodes.append(episode);
        }
    }
    return episodes;
}

QString sanitizedQuery(const QString &query)
{
    qsizetype start = 0;
    while (start < query.size() && (query.at(start) == QLatin1Char('-') || query.at(start).isSpace())) {
        ++start;
    }
    return query.mid(start).trimmed();
}

QString runtimeDirectoryPath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + QStringLiteral("/ani-desk");
    QDir().mkpath(directory);
    return directory;
}

QString historyDirectoryPath()
{
    const QString stateHome = qEnvironmentVariable("XDG_STATE_HOME");
    const QString base = stateHome.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state") : stateHome;
    return base + QStringLiteral("/ani-desk/ani-cli");
}

QString menuCaptureScriptPath()
{
    const QString applicationDirectory = QCoreApplication::applicationDirPath();
    const QString installedPath = applicationDirectory + QStringLiteral("/../libexec/ani-desk/menu-capture.sh");
    if (QFileInfo::exists(installedPath)) {
        return QDir::cleanPath(installedPath);
    }
    return applicationDirectory + QStringLiteral("/menu-capture.sh");
}
}

QVariantMap AniCliError::toVariantMap() const
{
    QVariantMap map;
    map.insert(QStringLiteral("kind"), kind);
    map.insert(QStringLiteral("title"), title);
    map.insert(QStringLiteral("message"), message);
    map.insert(QStringLiteral("stderr"), standardError);
    return map;
}

AniCliBackend::AniCliBackend(QObject *parent)
    : QObject(parent)
{
    m_socketPollTimer.setInterval(SocketPollIntervalMilliseconds);
    connect(&m_socketPollTimer, &QTimer::timeout, this, &AniCliBackend::pollPlayerSocket);
}

AniCliBackend::~AniCliBackend()
{
    cancel();
}

void AniCliBackend::searchAnime(const QString &rawQuery, const AniCliOptions &options)
{
    cancel();
    const QString query = sanitizedQuery(rawQuery);
    if (!requireBinary() || !requireQuery(query)) {
        return;
    }
    const QString capturePath = nextCapturePath();
    launch({query}, capturePath, buildEnvironment(options, capturePath, QString()), SearchTimeoutMilliseconds, [this, capturePath, query](const ProcessRunner::Outcome &outcome) {
        handleSearchOutcome(outcome, capturePath, query);
    });
}

void AniCliBackend::listEpisodes(const QString &rawQuery, int index, const AniCliOptions &options)
{
    cancel();
    const QString query = sanitizedQuery(rawQuery);
    if (!requireBinary() || !requireQuery(query)) {
        return;
    }
    const QString capturePath = nextCapturePath();
    const QStringList arguments{QStringLiteral("-S"), QString::number(index), query};
    launch(arguments, capturePath, buildEnvironment(options, capturePath, QString()), EpisodesTimeoutMilliseconds, [this, capturePath](const ProcessRunner::Outcome &outcome) {
        handleEpisodesOutcome(outcome, capturePath);
    });
}

void AniCliBackend::playEpisode(const QString &rawQuery, int index, const QString &episode, const AniCliOptions &options)
{
    cancel();
    const QString query = sanitizedQuery(rawQuery);
    if (!requireBinary() || !requireQuery(query)) {
        return;
    }

    m_socketPath = runtimeDirectoryPath() + QStringLiteral("/mpv-%1.sock").arg(QCoreApplication::applicationPid());
    QFile::remove(m_socketPath);

    QString playerFlags = QStringLiteral("--input-ipc-server=%1").arg(m_socketPath);
    if (options.startSeconds > 0.0) {
        playerFlags += QStringLiteral(" --start=%1").arg(options.startSeconds, 0, 'f', 1);
    }
    if (options.subtitleDelaySeconds != 0.0) {
        playerFlags += QStringLiteral(" --sub-delay=%1").arg(options.subtitleDelaySeconds, 0, 'f', 2);
    }

    QStringList arguments{
        QStringLiteral("-S"),
        QString::number(index),
        QStringLiteral("-e"),
        episode,
        QStringLiteral("--no-detach"),
        QStringLiteral("--exit-after-play"),
    };
    if (options.mode == QLatin1String("dub")) {
        arguments << QStringLiteral("--dub");
    }
    arguments << QStringLiteral("-q") << options.quality;
    if (options.skipIntro) {
        arguments << QStringLiteral("--skip");
    }
    arguments << query;

    m_playerReady = false;
    m_playbackClock.start();
    m_socketPollTimer.start();
    const QString capturePath = nextCapturePath();
    launch(arguments, capturePath, buildEnvironment(options, capturePath, playerFlags), 0, [this](const ProcessRunner::Outcome &outcome) {
        handlePlaybackOutcome(outcome);
    });
}

void AniCliBackend::cancel()
{
    ProcessRunner *runner = m_activeRunner;
    m_activeRunner = nullptr;
    releasePlaybackSession();
    if (runner) {
        runner->cancel();
    }
}

bool AniCliBackend::requireBinary()
{
    if (!QStandardPaths::findExecutable(aniCliName).isEmpty()) {
        return true;
    }
    emit failed(makeError(QStringLiteral("missingBinary"), QStringLiteral("ani-cli not found"), QStringLiteral("Install ani-cli, then reopen Ani-Desk.")));
    return false;
}

bool AniCliBackend::requireQuery(const QString &query)
{
    if (!query.isEmpty()) {
        return true;
    }
    emit failed(makeError(QStringLiteral("noResults"), QStringLiteral("Nothing to search"), QStringLiteral("Enter a title to search for.")));
    return false;
}

QString AniCliBackend::nextCapturePath()
{
    return runtimeDirectoryPath() + QStringLiteral("/capture-%1-%2.txt").arg(QCoreApplication::applicationPid()).arg(m_captureSequence++);
}

QProcessEnvironment AniCliBackend::buildEnvironment(const AniCliOptions &options, const QString &capturePath, const QString &playerFlags) const
{
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("ANI_CLI_MENU"), menuCaptureScriptPath());
    environment.insert(QStringLiteral("ANI_CLI_HIST_DIR"), historyDirectoryPath());
    environment.insert(QStringLiteral("ANI_DESK_CAPTURE"), capturePath);
    environment.insert(QStringLiteral("TERM"), QStringLiteral("dumb"));
    environment.insert(QStringLiteral("ANI_CLI_MODE"), options.mode == QLatin1String("dub") ? QStringLiteral("dub") : QStringLiteral("sub"));
    environment.insert(QStringLiteral("ANI_CLI_QUALITY"), options.quality);
    if (!playerFlags.isEmpty()) {
        environment.insert(QStringLiteral("ANI_CLI_PLAYER_FLAGS"), playerFlags);
    }
    return environment;
}

void AniCliBackend::launch(const QStringList &arguments, const QString &capturePath, const QProcessEnvironment &environment, int timeoutMilliseconds, OutcomeHandler handler)
{
    auto *runner = new ProcessRunner(this);
    m_activeRunner = runner;
    connect(runner, &ProcessRunner::finished, this, [this, runner, capturePath, handler = std::move(handler)](const ProcessRunner::Outcome &outcome) {
        if (m_activeRunner == runner) {
            m_activeRunner = nullptr;
        }
        runner->deleteLater();
        if (!outcome.cancelled) {
            handler(outcome);
        }
        QFile::remove(capturePath);
    });
    runner->start(QStandardPaths::findExecutable(aniCliName), arguments, environment, timeoutMilliseconds);
}

void AniCliBackend::handleSearchOutcome(const ProcessRunner::Outcome &outcome, const QString &capturePath, const QString &query)
{
    const QStringList lines = readCaptureLines(capturePath);
    if (lines.isEmpty()) {
        emit failed(classifyFailure(outcome));
        return;
    }

    const QString prompt = lines.first();
    if (prompt.startsWith(selectAnimePrompt)) {
        emit searchCompleted(parseSearchEntries(lines.mid(1)));
        return;
    }
    if (prompt.startsWith(selectEpisodePrompt)) {
        emit searchCompleted(QList<SearchEntry>{SearchEntry{1, query}});
        return;
    }
    emit failed(classifyFailure(outcome));
}

void AniCliBackend::handleEpisodesOutcome(const ProcessRunner::Outcome &outcome, const QString &capturePath)
{
    const QStringList lines = readCaptureLines(capturePath);
    if (lines.size() < 2 || !lines.first().startsWith(selectEpisodePrompt)) {
        emit failed(classifyFailure(outcome));
        return;
    }
    emit episodesCompleted(parseEpisodeNumbers(lines.mid(1)));
}

void AniCliBackend::handlePlaybackOutcome(const ProcessRunner::Outcome &outcome)
{
    const bool wasReady = m_playerReady;
    const double positionSeconds = m_watcher ? m_watcher->positionSeconds() : 0.0;
    const double durationSeconds = m_watcher ? m_watcher->durationSeconds() : 0.0;
    const bool subtitleDelayReported = m_watcher && m_watcher->hasSubtitleDelay();
    const double subtitleDelaySeconds = subtitleDelayReported ? m_watcher->subtitleDelaySeconds() : 0.0;
    releasePlaybackSession();
    if (subtitleDelayReported) {
        emit subtitleDelayChanged(subtitleDelaySeconds);
    }

    if (!wasReady) {
        emit failed(classifyFailure(outcome));
        return;
    }
    const bool finishedNormally = !outcome.crashed && (outcome.exitCode == 0 || outcome.exitCode == PlayerExitCodeQuit);
    if (finishedNormally) {
        emit playbackEnded(positionSeconds, durationSeconds);
        return;
    }
    emit failed(makeError(QStringLiteral("playerCrashed"), QStringLiteral("Player closed unexpectedly"), QStringLiteral("mpv exited with code %1.").arg(outcome.exitCode), outcome.standardError));
}

void AniCliBackend::pollPlayerSocket()
{
    if (QFile::exists(m_socketPath)) {
        m_socketPollTimer.stop();
        m_playerReady = true;
        m_watcher = new MpvIpcWatcher(this);
        m_watcher->connectToSocket(m_socketPath);
        emit playbackStarted();
        return;
    }
    if (m_playbackClock.hasExpired(PlayerSocketTimeoutMilliseconds)) {
        cancel();
        emit failed(makeError(QStringLiteral("timeout"), QStringLiteral("Player did not start"), QStringLiteral("mpv did not open its IPC socket in time."), QString()));
    }
}

void AniCliBackend::releasePlaybackSession()
{
    m_socketPollTimer.stop();
    if (m_watcher) {
        m_watcher->deleteLater();
        m_watcher = nullptr;
    }
    if (!m_socketPath.isEmpty()) {
        QFile::remove(m_socketPath);
        m_socketPath.clear();
    }
    m_playerReady = false;
}
