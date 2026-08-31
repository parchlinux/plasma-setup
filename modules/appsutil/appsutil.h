// SPDX-FileCopyrightText: 2026 Parch Linux
//
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QMap>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <qqmlintegration.h>

class AppsUtil : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(bool flatpakAvailable READ isFlatpakAvailable CONSTANT)
    Q_PROPERTY(QString currentInstallingApp READ currentInstallingApp NOTIFY currentInstallingAppChanged)

public:
    explicit AppsUtil(QObject *parent = nullptr);

    bool isBusy() const;
    bool isFlatpakAvailable() const;
    QString currentInstallingApp() const;

    Q_INVOKABLE bool isAppInstalled(const QString &appId) const;
    Q_INVOKABLE QString appStatus(const QString &appId) const;
    Q_INVOKABLE void installApps(const QStringList &appIds);
    Q_INVOKABLE void installApp(const QString &appId);
    Q_INVOKABLE void cancelInstallations();

Q_SIGNALS:
    void busyChanged();
    void currentInstallingAppChanged();
    void appStatusChanged(const QString &appId, const QString &status);
    void allInstallationsFinished();
    void logMessage(const QString &message);

private Q_SLOTS:
    void processNextInQueue();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);

private:
    QStringList m_installQueue;
    QString m_currentApp;
    QProcess *m_process = nullptr;
    QMap<QString, QString> m_appStatuses;
};
