#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QVariantList>

class DependencyChecker final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)
    Q_PROPERTY(QString distroName READ distroName NOTIFY stateChanged)
    Q_PROPERTY(QString distroId READ distroId NOTIFY stateChanged)
    Q_PROPERTY(QString installCommand READ installCommand NOTIFY stateChanged)
    Q_PROPERTY(bool canInstallWithPkexec READ canInstallWithPkexec NOTIFY stateChanged)
    Q_PROPERTY(QString manualSteps READ manualSteps NOTIFY stateChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY stateChanged)

public:
    explicit DependencyChecker(QObject *parent = nullptr);

    QVariantList items() const;
    bool ready() const;
    QString distroName() const;
    QString distroId() const;
    QString installCommand() const;
    bool canInstallWithPkexec() const;
    QString manualSteps() const;
    bool installing() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void runInstall();

    static QString findBash();
    static QString findAniCliScript();

signals:
    void stateChanged();
    void installFinished(bool ok, const QString &log);

private:
    void handleInstallProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void finishInstall(bool ok, const QString &log);

    QVariantList m_items;
    bool m_ready = false;
    QString m_distroName;
    QString m_distroId;
    QString m_installCommand;
    QString m_manualSteps;
    bool m_canInstallWithPkexec = false;
    bool m_installing = false;
    QProcess m_installProcess;
};
