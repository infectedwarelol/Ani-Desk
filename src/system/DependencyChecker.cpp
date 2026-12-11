#include "system/DependencyChecker.h"

#include "system/OsRelease.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QStandardPaths>

namespace
{
enum class Family { Arch, Debian, Fedora, OpenSuse, SteamOs, Windows, Unknown };

struct Requirement
{
    QString name;
    bool required;
    QString purpose;
};

struct InstallPlan
{
    QString command;
    QStringList manualSteps;
};

const QList<Requirement> requirements{
    {QStringLiteral("ani-cli"), true, QStringLiteral("Search and stream engine")},
    {QStringLiteral("mpv"), true, QStringLiteral("Video player")},
    {QStringLiteral("curl"), true, QStringLiteral("Network transfers")},
    {QStringLiteral("grep"), true, QStringLiteral("Text filtering")},
    {QStringLiteral("sed"), true, QStringLiteral("Text processing")},
    {QStringLiteral("fzf"), false, QStringLiteral("Interactive episode menu")},
    {QStringLiteral("yt-dlp"), false, QStringLiteral("Stream extraction fallback")},
    {QStringLiteral("ffmpeg"), false, QStringLiteral("Media muxing")},
    {QStringLiteral("ani-skip"), false, QStringLiteral("Intro and outro skipping")},
};

const QList<Requirement> windowsRequirements{
    {QStringLiteral("bash"), true, QStringLiteral("Shell that runs ani-cli (Git for Windows)")},
    {QStringLiteral("ani-cli"), true, QStringLiteral("Search and stream engine")},
    {QStringLiteral("mpv"), true, QStringLiteral("Video player")},
    {QStringLiteral("curl"), true, QStringLiteral("Network transfers")},
    {QStringLiteral("yt-dlp"), false, QStringLiteral("Stream extraction fallback")},
    {QStringLiteral("ffmpeg"), false, QStringLiteral("Media muxing")},
};

const QString upstreamAniCliStep = QStringLiteral("curl -fsSL https://raw.githubusercontent.com/pystardust/ani-cli/master/ani-cli -o ~/.local/bin/ani-cli && chmod +x ~/.local/bin/ani-cli");

Family familyFromTokens(const QStringList &tokens)
{
    if (tokens.contains(QLatin1String("windows"))) {
        return Family::Windows;
    }
    if (tokens.contains(QLatin1String("steamos"))) {
        return Family::SteamOs;
    }
    if (tokens.contains(QLatin1String("arch"))) {
        return Family::Arch;
    }
    if (tokens.contains(QLatin1String("debian")) || tokens.contains(QLatin1String("ubuntu"))) {
        return Family::Debian;
    }
    if (tokens.contains(QLatin1String("fedora"))) {
        return Family::Fedora;
    }
    if (tokens.contains(QLatin1String("opensuse")) || tokens.contains(QLatin1String("opensuse-tumbleweed")) || tokens.contains(QLatin1String("opensuse-leap")) || tokens.contains(QLatin1String("suse")) || tokens.contains(QLatin1String("sles"))) {
        return Family::OpenSuse;
    }
    return Family::Unknown;
}

bool isInstalled(const QString &name)
{
    if (name == QLatin1String("bash")) {
        return !DependencyChecker::findBash().isEmpty();
    }
    if (name == QLatin1String("ani-cli")) {
        return !DependencyChecker::findAniCliScript().isEmpty();
    }
    if (!QStandardPaths::findExecutable(name).isEmpty()) {
        return true;
    }
    if (name == QLatin1String("mpv")) {
        return QFileInfo::exists(QDir::homePath() + QStringLiteral("/.local/share/flatpak/app/io.mpv.Mpv"))
            || QFileInfo::exists(QStringLiteral("/var/lib/flatpak/app/io.mpv.Mpv"));
    }
    return false;
}

QStringList selectMissing(const QStringList &missing, const QStringList &candidates)
{
    QStringList selected;
    for (const QString &candidate : candidates) {
        if (missing.contains(candidate)) {
            selected.append(candidate);
        }
    }
    return selected;
}

InstallPlan buildInstallPlan(Family family, const QStringList &missing)
{
    InstallPlan plan;
    switch (family) {
    case Family::Arch: {
        const QStringList packages = selectMissing(missing, {QStringLiteral("mpv"), QStringLiteral("fzf"), QStringLiteral("curl"), QStringLiteral("yt-dlp"), QStringLiteral("ffmpeg")});
        if (!packages.isEmpty()) {
            plan.command = QStringLiteral("pacman -S --needed --noconfirm ") + packages.join(QLatin1Char(' '));
        }
        QStringList aurPackages;
        if (missing.contains(QLatin1String("ani-cli"))) {
            aurPackages.append(QStringLiteral("ani-cli"));
        }
        if (missing.contains(QLatin1String("ani-skip"))) {
            aurPackages.append(QStringLiteral("ani-skip-git"));
        }
        if (!aurPackages.isEmpty()) {
            plan.manualSteps.append(QStringLiteral("yay -S ") + aurPackages.join(QLatin1Char(' ')));
        }
        break;
    }
    case Family::Debian: {
        const QStringList packages = selectMissing(missing, {QStringLiteral("ani-cli"), QStringLiteral("mpv"), QStringLiteral("fzf"), QStringLiteral("curl"), QStringLiteral("yt-dlp"), QStringLiteral("ffmpeg")});
        if (!packages.isEmpty()) {
            plan.command = QStringLiteral("apt-get install -y ") + packages.join(QLatin1Char(' '));
        }
        break;
    }
    case Family::Fedora: {
        const QStringList packages = selectMissing(missing, {QStringLiteral("mpv"), QStringLiteral("fzf"), QStringLiteral("curl"), QStringLiteral("yt-dlp")});
        if (!packages.isEmpty()) {
            plan.command = QStringLiteral("dnf install -y ") + packages.join(QLatin1Char(' '));
        }
        if (missing.contains(QLatin1String("ani-cli"))) {
            plan.manualSteps.append(QStringLiteral("sudo dnf copr enable derisis13/ani-cli"));
            plan.manualSteps.append(QStringLiteral("sudo dnf install ani-cli"));
        }
        break;
    }
    case Family::OpenSuse: {
        const QStringList packages = selectMissing(missing, {QStringLiteral("mpv"), QStringLiteral("fzf"), QStringLiteral("curl"), QStringLiteral("yt-dlp"), QStringLiteral("ffmpeg")});
        if (!packages.isEmpty()) {
            plan.command = QStringLiteral("zypper --non-interactive install ") + packages.join(QLatin1Char(' '));
        }
        if (missing.contains(QLatin1String("ani-cli"))) {
            plan.manualSteps.append(upstreamAniCliStep);
        }
        break;
    }
    case Family::SteamOs:
        if (missing.contains(QLatin1String("mpv"))) {
            plan.manualSteps.append(QStringLiteral("flatpak install --user flathub io.mpv.Mpv"));
        }
        if (missing.contains(QLatin1String("ani-cli"))) {
            plan.manualSteps.append(upstreamAniCliStep);
        }
        break;
    case Family::Windows:
        if (missing.contains(QLatin1String("bash"))) {
            plan.manualSteps.append(QStringLiteral("winget install --id Git.Git -e"));
        }
        if (missing.contains(QLatin1String("ani-cli")) || missing.contains(QLatin1String("mpv"))) {
            plan.manualSteps.append(QStringLiteral("Install Scoop from https://scoop.sh"));
        }
        if (missing.contains(QLatin1String("ani-cli"))) {
            plan.manualSteps.append(QStringLiteral("scoop bucket add extras"));
            plan.manualSteps.append(QStringLiteral("scoop install ani-cli"));
        }
        if (missing.contains(QLatin1String("mpv"))) {
            plan.manualSteps.append(QStringLiteral("scoop install mpv"));
        }
        if (missing.contains(QLatin1String("curl"))) {
            plan.manualSteps.append(QStringLiteral("curl.exe ships with Windows 10 1803 and later; make sure System32 is on PATH"));
        }
        if (missing.contains(QLatin1String("yt-dlp"))) {
            plan.manualSteps.append(QStringLiteral("winget install --id yt-dlp.yt-dlp -e"));
        }
        if (missing.contains(QLatin1String("ffmpeg"))) {
            plan.manualSteps.append(QStringLiteral("winget install --id Gyan.FFmpeg -e"));
        }
        break;
    case Family::Unknown:
        if (!missing.isEmpty()) {
            plan.manualSteps.append(QStringLiteral("Install with your package manager: ") + missing.join(QLatin1Char(' ')));
        }
        break;
    }
    return plan;
}
}

DependencyChecker::DependencyChecker(QObject *parent)
    : QObject(parent)
{
    connect(&m_installProcess, &QProcess::finished, this, &DependencyChecker::handleInstallProcessFinished);
    connect(&m_installProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && m_installing) {
            finishInstall(false, m_installProcess.errorString());
        }
    });
}

QVariantList DependencyChecker::items() const
{
    return m_items;
}

bool DependencyChecker::ready() const
{
    return m_ready;
}

QString DependencyChecker::distroName() const
{
    return m_distroName;
}

QString DependencyChecker::distroId() const
{
    return m_distroId;
}

QString DependencyChecker::installCommand() const
{
    return m_installCommand;
}

bool DependencyChecker::canInstallWithPkexec() const
{
    return m_canInstallWithPkexec;
}

QString DependencyChecker::manualSteps() const
{
    return m_manualSteps;
}

bool DependencyChecker::installing() const
{
    return m_installing;
}

void DependencyChecker::refresh()
{
    const QHash<QString, QString> release = OsRelease::read();
    m_distroId = release.value(QStringLiteral("ID"));
    m_distroName = release.value(QStringLiteral("PRETTY_NAME"), release.value(QStringLiteral("NAME"), m_distroId));
    if (m_distroName.isEmpty()) {
        m_distroName = QStringLiteral("Unknown");
    }

    const QStringList idTokens = (release.value(QStringLiteral("ID")) + QLatin1Char(' ') + release.value(QStringLiteral("ID_LIKE")))
                                     .split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const Family family = familyFromTokens(idTokens);

    const QList<Requirement> &activeRequirements = family == Family::Windows ? windowsRequirements : requirements;
    QStringList missingNames;
    QVariantList items;
    bool ready = true;
    for (const Requirement &requirement : activeRequirements) {
        const bool found = isInstalled(requirement.name);
        if (requirement.required && !found) {
            ready = false;
        }
        if (!found) {
            missingNames.append(requirement.name);
        }
        QVariantMap item;
        item.insert(QStringLiteral("name"), requirement.name);
        item.insert(QStringLiteral("required"), requirement.required);
        item.insert(QStringLiteral("found"), found);
        item.insert(QStringLiteral("purpose"), requirement.purpose);
        items.append(item);
    }

    const InstallPlan plan = buildInstallPlan(family, missingNames);
    m_items = items;
    m_ready = ready;
    m_installCommand = plan.command;
    m_manualSteps = plan.manualSteps.join(QLatin1Char('\n'));
    m_canInstallWithPkexec = family != Family::SteamOs
        && family != Family::Windows
        && !plan.command.isEmpty()
        && !QStandardPaths::findExecutable(QStringLiteral("pkexec")).isEmpty();
    emit stateChanged();
}

void DependencyChecker::runInstall()
{
    if (m_installing) {
        return;
    }
    const QString pkexecPath = QStandardPaths::findExecutable(QStringLiteral("pkexec"));
    if (!m_canInstallWithPkexec || pkexecPath.isEmpty()) {
        emit installFinished(false, QStringLiteral("Automatic install is not available on this system."));
        return;
    }

    m_installing = true;
    emit stateChanged();
    m_installProcess.setProcessChannelMode(QProcess::MergedChannels);
    m_installProcess.start(pkexecPath, m_installCommand.split(QLatin1Char(' '), Qt::SkipEmptyParts));
}

void DependencyChecker::handleInstallProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    const QString log = QString::fromUtf8(m_installProcess.readAll());
    finishInstall(exitStatus == QProcess::NormalExit && exitCode == 0, log);
}

void DependencyChecker::finishInstall(bool ok, const QString &log)
{
    m_installing = false;
    refresh();
    emit installFinished(ok, log);
}

QString DependencyChecker::findBash()
{
#ifdef Q_OS_WIN
    const QString system32 = QDir::cleanPath(QDir::fromNativeSeparators(qEnvironmentVariable("SystemRoot", QStringLiteral("C:/Windows")) + QStringLiteral("/System32")));
    QStringList searchDirectories;
    for (const QString &directory : qEnvironmentVariable("PATH").split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        if (QDir::cleanPath(QDir::fromNativeSeparators(directory.trimmed())).compare(system32, Qt::CaseInsensitive) != 0) {
            searchDirectories.append(directory);
        }
    }
    const QString onPath = QStandardPaths::findExecutable(QStringLiteral("bash.exe"), searchDirectories);
    if (!onPath.isEmpty()) {
        return onPath;
    }

    const QStringList programFilesRoots{
        qEnvironmentVariable("ProgramFiles"),
        qEnvironmentVariable("ProgramFiles(x86)"),
    };
    for (const QString &root : programFilesRoots) {
        const QString candidate = QDir(root).filePath(QStringLiteral("Git/bin/bash.exe"));
        if (!root.isEmpty() && QFileInfo(candidate).isFile()) {
            return candidate;
        }
    }

    const QString gitExecutable = QStandardPaths::findExecutable(QStringLiteral("git.exe"));
    if (!gitExecutable.isEmpty()) {
        QDir gitRoot = QFileInfo(gitExecutable).absoluteDir();
        if (gitRoot.cdUp()) {
            const QString candidate = gitRoot.filePath(QStringLiteral("bin/bash.exe"));
            if (QFileInfo(candidate).isFile()) {
                return candidate;
            }
        }
    }
    return QString();
#else
    return QStandardPaths::findExecutable(QStringLiteral("bash"));
#endif
}

QString DependencyChecker::findAniCliScript()
{
#ifdef Q_OS_WIN
    QStringList candidates;
    for (const QString &directory : qEnvironmentVariable("PATH").split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        candidates.append(QDir(QDir::fromNativeSeparators(directory.trimmed())).filePath(QStringLiteral("ani-cli")));
    }
    const QString scoopRoot = QDir(QDir::homePath()).filePath(QStringLiteral("scoop"));
    candidates.append(QDir(scoopRoot).filePath(QStringLiteral("shims/ani-cli")));
    candidates.append(QDir(scoopRoot).filePath(QStringLiteral("apps/ani-cli/current/ani-cli")));
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) {
            return QDir::cleanPath(candidate);
        }
    }
    return QString();
#else
    return QStandardPaths::findExecutable(QStringLiteral("ani-cli"));
#endif
}
