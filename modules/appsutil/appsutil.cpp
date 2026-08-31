// SPDX-FileCopyrightText: 2026 Parch Linux
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "appsutil.h"

#include <QDebug>
#include <QStandardPaths>

AppsUtil::AppsUtil(QObject *parent)
    : QObject(parent)
{
}

bool AppsUtil::isBusy() const
{
    return (m_process && m_process->state() != QProcess::NotRunning) || !m_installQueue.isEmpty();
}

bool AppsUtil::isFlatpakAvailable() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty();
}

QString AppsUtil::currentInstallingApp() const
{
    return m_currentApp;
}

bool AppsUtil::isAppInstalled(const QString &appId) const
{
    if (!isFlatpakAvailable()) {
        return false;
    }

    QProcess checkProcess;
    checkProcess.start(QStringLiteral("flatpak"), {QStringLiteral("info"), appId});
    checkProcess.waitForFinished(3000);
    return (checkProcess.exitStatus() == QProcess::NormalExit && checkProcess.exitCode() == 0);
}

QString AppsUtil::appStatus(const QString &appId) const
{
    if (m_appStatuses.contains(appId)) {
        return m_appStatuses.value(appId);
    }
    if (isAppInstalled(appId)) {
        return QStringLiteral("installed");
    }
    return QStringLiteral("not_installed");
}

void AppsUtil::installApps(const QStringList &appIds)
{
    for (const QString &appId : appIds) {
        if (!appId.trimmed().isEmpty() && !m_installQueue.contains(appId) && !isAppInstalled(appId)) {
            m_installQueue.append(appId);
            m_appStatuses[appId] = QStringLiteral("queued");
            Q_EMIT appStatusChanged(appId, QStringLiteral("queued"));
        }
    }

    if (!m_process || m_process->state() == QProcess::NotRunning) {
        processNextInQueue();
    }
}

void AppsUtil::installApp(const QString &appId)
{
    installApps(QStringList{appId});
}

void AppsUtil::cancelInstallations()
{
    m_installQueue.clear();
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(2000);
    }
    m_currentApp.clear();
    Q_EMIT currentInstallingAppChanged();
    Q_EMIT busyChanged();
}

void AppsUtil::processNextInQueue()
{
    if (m_installQueue.isEmpty()) {
        m_currentApp.clear();
        Q_EMIT currentInstallingAppChanged();
        Q_EMIT busyChanged();
        Q_EMIT allInstallationsFinished();
        return;
    }

    m_currentApp = m_installQueue.takeFirst();
    Q_EMIT currentInstallingAppChanged();
    Q_EMIT busyChanged();

    m_appStatuses[m_currentApp] = QStringLiteral("installing");
    Q_EMIT appStatusChanged(m_currentApp, QStringLiteral("installing"));

    if (!m_process) {
        m_process = new QProcess(this);
        connect(m_process, &QProcess::finished, this, &AppsUtil::onProcessFinished);
        connect(m_process, &QProcess::errorOccurred, this, &AppsUtil::onProcessError);
    }

    // Always install via user flatpak in Parch Bootc to ensure user persistence and zero mutation to /usr
    const QStringList arguments = {QStringLiteral("install"),
                                   QStringLiteral("--user"),
                                   QStringLiteral("--noninteractive"),
                                   QStringLiteral("-y"),
                                   QStringLiteral("flathub"),
                                   m_currentApp};

    Q_EMIT logMessage(QStringLiteral("Installing %1 via Flatpak...").arg(m_currentApp));
    m_process->start(QStringLiteral("flatpak"), arguments);
}

void AppsUtil::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    const bool success = (exitStatus == QProcess::NormalExit && exitCode == 0);
    const QString status = success ? QStringLiteral("installed") : QStringLiteral("failed");

    m_appStatuses[m_currentApp] = status;
    Q_EMIT appStatusChanged(m_currentApp, status);
    Q_EMIT logMessage(QStringLiteral("Finished %1 with status: %2").arg(m_currentApp, status));

    processNextInQueue();
}

void AppsUtil::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    m_appStatuses[m_currentApp] = QStringLiteral("failed");
    Q_EMIT appStatusChanged(m_currentApp, QStringLiteral("failed"));
    processNextInQueue();
}

#include "moc_appsutil.cpp"
