// SPDX-FileCopyrightText: 2026 Parch Linux
//
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QProcess>
#include <qqmlintegration.h>

class BootcUtil : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(bool bootcAvailable READ isBootcAvailable CONSTANT)

public:
    explicit BootcUtil(QObject *parent = nullptr);

    bool isBusy() const;
    bool isBootcAvailable() const;

    Q_INVOKABLE void checkUpgrade();
    Q_INVOKABLE void applyUpgrade();
    Q_INVOKABLE void rollback();
    Q_INVOKABLE void fetchStatus();

Q_SIGNALS:
    void busyChanged();
    void upgradeCheckFinished(bool updateAvailable, const QString &details);
    void operationFinished(bool success, const QString &message);
    void statusReceived(const QString &statusJson);

private:
    QProcess *m_process = nullptr;
};
