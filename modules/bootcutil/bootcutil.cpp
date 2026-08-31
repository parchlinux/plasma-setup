// SPDX-FileCopyrightText: 2026 Parch Linux
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "bootcutil.h"

#include <QStandardPaths>

BootcUtil::BootcUtil(QObject *parent)
    : QObject(parent)
{
}

bool BootcUtil::isBusy() const
{
    return (m_process && m_process->state() != QProcess::NotRunning);
}

bool BootcUtil::isBootcAvailable() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("bootc")).isEmpty();
}

void BootcUtil::checkUpgrade()
{
    if (!isBootcAvailable() || isBusy()) {
        Q_EMIT upgradeCheckFinished(false, QStringLiteral("bootc not available or busy"));
        return;
    }

    if (!m_process) {
        m_process = new QProcess(this);
    }

    Q_EMIT busyChanged();

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status);
        disconnect(m_process, nullptr, this, nullptr);
        Q_EMIT busyChanged();
        const QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput() + m_process->readAllStandardError());
        const bool updateAvailable = (exitCode == 0 && !output.contains(QStringLiteral("No update available"), Qt::CaseInsensitive));
        Q_EMIT upgradeCheckFinished(updateAvailable, output);
    });

    m_process->start(QStringLiteral("bootc"), {QStringLiteral("upgrade"), QStringLiteral("--check")});
}

void BootcUtil::applyUpgrade()
{
    if (!isBootcAvailable() || isBusy()) {
        Q_EMIT operationFinished(false, QStringLiteral("bootc not available or busy"));
        return;
    }

    if (!m_process) {
        m_process = new QProcess(this);
    }

    Q_EMIT busyChanged();

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status);
        disconnect(m_process, nullptr, this, nullptr);
        Q_EMIT busyChanged();
        const QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput() + m_process->readAllStandardError());
        Q_EMIT operationFinished(exitCode == 0, output);
    });

    m_process->start(QStringLiteral("bootc"), {QStringLiteral("upgrade")});
}

void BootcUtil::rollback()
{
    if (!isBootcAvailable() || isBusy()) {
        Q_EMIT operationFinished(false, QStringLiteral("bootc not available or busy"));
        return;
    }

    if (!m_process) {
        m_process = new QProcess(this);
    }

    Q_EMIT busyChanged();

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status);
        disconnect(m_process, nullptr, this, nullptr);
        Q_EMIT busyChanged();
        const QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput() + m_process->readAllStandardError());
        Q_EMIT operationFinished(exitCode == 0, output);
    });

    m_process->start(QStringLiteral("bootc"), {QStringLiteral("rollback")});
}

void BootcUtil::fetchStatus()
{
    if (!isBootcAvailable() || isBusy()) {
        Q_EMIT statusReceived(QStringLiteral("{}"));
        return;
    }

    if (!m_process) {
        m_process = new QProcess(this);
    }

    Q_EMIT busyChanged();

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(status);
        disconnect(m_process, nullptr, this, nullptr);
        Q_EMIT busyChanged();
        if (exitCode == 0) {
            const QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput());
            Q_EMIT statusReceived(output);
        } else {
            Q_EMIT statusReceived(QStringLiteral("{}"));
        }
    });

    m_process->start(QStringLiteral("bootc"), {QStringLiteral("status"), QStringLiteral("--json")});
}

#include "moc_bootcutil.cpp"
