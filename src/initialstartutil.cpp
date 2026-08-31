// SPDX-FileCopyrightText: 2023 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2025 Kristen McWilliam <kristen@kde.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "initialstartutil.h"
#include "displayutil.h"
#include "plasmasetup_debug.h"

#include <KAuth/Action>
#include <KAuth/ExecuteJob>
#include <KLocalizedString>

#include <QApplication>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusMessage>

InitialStartUtil::InitialStartUtil(QObject *parent)
    : QObject{parent}
    , m_accountController(AccountController::instance())
{
    QList<QWindow *> topLevelWindows = QGuiApplication::topLevelWindows();
    m_window = topLevelWindows.isEmpty() ? nullptr : topLevelWindows.first();
    disablePlasmaSetupAutologin();
}

QString InitialStartUtil::distroName() const
{
    return m_osrelease.name();
}

void InitialStartUtil::finish()
{
    doUserCreationSteps();
    createCompletionFlag();
    applyParchConfigurations();

    if (runningAsPlasmaSetupUser()) {
        logOut();
    } else {
        QCoreApplication::quit();
    }
}

void InitialStartUtil::doUserCreationSteps()
{
    if (m_accountController->hasExistingUsers()) {
        qCInfo(PlasmaSetup) << "Skipping user creation steps since existing users were detected.";
        return;
    }

    const bool userCreated = m_accountController->createUser();
    if (!userCreated) {
        qCWarning(PlasmaSetup) << "Failed to create user:" << m_accountController->username();
        // TODO: Handle the error appropriately, e.g., show a message to the user
        return;
    }

    // Temporarily disabling the automatic session transition because using SDDM's
    // Autologin causes some issues, like being unable to create a wallet and potentially
    // connecting to new wifi networks until after a reboot. This isn't an issue when the user
    // logs in normally with their password. Re-enable these when we can ensure the automatic
    // transition doesn't cause such issues.
    // setNewUserTempAutologin();
    // createNewUserAutostartHook();

    DisplayUtil displayUtil;
    displayUtil.setGlobalThemeForNewUser(m_window, m_accountController->username());
    displayUtil.setScalingForNewUser(m_window, m_accountController->username());
}

void InitialStartUtil::disablePlasmaSetupAutologin()
{
    if (!runningAsPlasmaSetupUser()) {
        qCInfo(PlasmaSetup) << "Not running as plasma-setup user; skipping autologin removal.";
        return;
    }

    qCInfo(PlasmaSetup) << "Removing autologin configuration for plasma-setup user.";

    KAuth::Action action(QStringLiteral("org.kde.plasmasetup.removeautologin"));
    action.setParentWindow(m_window);
    action.setHelperId(QStringLiteral("org.kde.plasmasetup"));
    KAuth::ExecuteJob *job = action.execute();

    if (!job->exec()) {
        qCWarning(PlasmaSetup) << "Failed to remove autologin configuration:" << job->errorString();
    } else {
        qCInfo(PlasmaSetup) << "Autologin configuration removed successfully.";
    }
}

bool InitialStartUtil::runningAsPlasmaSetupUser()
{
    return (qgetenv("USER") == "plasma-setup");
}

void InitialStartUtil::logOut()
{
    m_session.requestLogout(SessionManagement::ConfirmationMode::Skip);
}

void InitialStartUtil::setNewUserTempAutologin()
{
    const QString username = m_accountController->username();
    qCInfo(PlasmaSetup) << "Setting temporary autologin for new user:" << username;

    KAuth::Action action(QStringLiteral("org.kde.plasmasetup.setnewusertempautologin"));
    action.setParentWindow(m_window);
    action.setHelperId(QStringLiteral("org.kde.plasmasetup"));
    action.setArguments({{QStringLiteral("username"), username}});
    KAuth::ExecuteJob *job = action.execute();

    if (!job->exec()) {
        qCWarning(PlasmaSetup) << "Failed to set temporary autologin for new user:" << job->errorString();
    } else {
        qCInfo(PlasmaSetup) << "Temporary autologin set for new user successfully.";
    }
}

void InitialStartUtil::createCompletionFlag()
{
    // Write Parch completion state file in user configuration ($HOME/.config/parch/plasma-setup-complete)
    const QString userConfigDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    QDir parchDir(userConfigDir + QStringLiteral("/parch"));
    if (!parchDir.exists()) {
        parchDir.mkpath(QStringLiteral("."));
    }
    QFile userFlagFile(parchDir.filePath(QStringLiteral("plasma-setup-complete")));
    if (userFlagFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QTextStream stream(&userFlagFile);
        stream << "Parch Plasma Setup completed at " << QDateTime::currentDateTimeUtc().toString(Qt::ISODate) << "Z\n";
        userFlagFile.close();
        qCInfo(PlasmaSetup) << "Parch user completion state written to" << userFlagFile.fileName();
    }

    if (runningAsPlasmaSetupUser()) {
        qCInfo(PlasmaSetup) << "Creating system-wide plasma-setup completion flag file.";

        KAuth::Action action(QStringLiteral("org.kde.plasmasetup.createflagfile"));
        action.setParentWindow(m_window);
        action.setHelperId(QStringLiteral("org.kde.plasmasetup"));
        KAuth::ExecuteJob *job = action.execute();

        if (!job->exec()) {
            qCWarning(PlasmaSetup) << "Failed to create completion flag file:" << job->errorString();
        } else {
            qCInfo(PlasmaSetup) << "Completion flag file created successfully.";
        }
    }
}

void InitialStartUtil::applyParchConfigurations()
{
    qCInfo(PlasmaSetup) << "Applying Parch Linux desktop configurations.";

    // 1. Kickoff menu icon
    QString kickoffIcon = QStringLiteral("/usr/share/pixmaps/parch-logo.svg");
    if (!QFile::exists(kickoffIcon)) {
        kickoffIcon = QStringLiteral("parch-logo");
    }

    QProcess::execute(QStringLiteral("kwriteconfig6"),
                      {QStringLiteral("--file"),
                       QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"),
                       QStringLiteral("--group"),
                       QStringLiteral("Containments"),
                       QStringLiteral("--group"),
                       QStringLiteral("1"),
                       QStringLiteral("--group"),
                       QStringLiteral("Applets"),
                       QStringLiteral("--group"),
                       QStringLiteral("2"),
                       QStringLiteral("--group"),
                       QStringLiteral("Configuration"),
                       QStringLiteral("--group"),
                       QStringLiteral("General"),
                       QStringLiteral("--key"),
                       QStringLiteral("icon"),
                       kickoffIcon});

    // 2. Parch Damavand Wallpaper
    const QStringList wallpaperCandidates = {
        QStringLiteral(
            "/usr/share/wallpapers/damavand/home/sohi/parch/art/artwork-parch/Wallpaper/build/parch-wallpapers/src/arts/Wallpaper/damavand/damavand-1.jpg"),
        QStringLiteral("/usr/share/wallpapers/damavand/damavand-1.jpg"),
        QStringLiteral("/usr/share/wallpapers/damavand.png"),
        QStringLiteral("/usr/share/wallpapers/Damavand/contents/images/5120x2880.png"),
    };

    QString wallpaperPath;
    for (const QString &candidate : wallpaperCandidates) {
        if (QFile::exists(candidate)) {
            wallpaperPath = candidate;
            break;
        }
    }

    if (QFile::exists(wallpaperPath)) {
        const QString jscript = QStringLiteral(
                                    "var allDesktops = desktops();\n"
                                    "for (var i = 0; i < allDesktops.length; i++) {\n"
                                    "    var d = allDesktops[i];\n"
                                    "    d.wallpaperPlugin = \"org.kde.image\";\n"
                                    "    d.currentConfigGroup = [\"Wallpaper\", \"org.kde.image\", \"General\"];\n"
                                    "    d.writeConfig(\"Image\", \"file://%1\");\n"
                                    "}\n")
                                    .arg(wallpaperPath);

        QDBusMessage msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.plasmashell"),
                                                          QStringLiteral("/PlasmaShell"),
                                                          QStringLiteral("org.kde.PlasmaShell"),
                                                          QStringLiteral("evaluateScript"));
        msg << jscript;
        QDBusConnection::sessionBus().call(msg);
    }
}

void InitialStartUtil::createNewUserAutostartHook()
{
    const QString username = m_accountController->username();
    qCInfo(PlasmaSetup) << "Creating autostart hook for new user:" << username;

    KAuth::Action action(QStringLiteral("org.kde.plasmasetup.createnewuserautostarthook"));
    action.setParentWindow(m_window);
    action.setHelperId(QStringLiteral("org.kde.plasmasetup"));
    action.setArguments({{QStringLiteral("username"), username}});
    KAuth::ExecuteJob *job = action.execute();

    if (!job->exec()) {
        qCWarning(PlasmaSetup) << "Failed to create autostart hook for new user:" << job->errorString();
    } else {
        qCInfo(PlasmaSetup) << "Autostart hook created successfully for new user.";
    }
}

#include "initialstartutil.moc"

#include "moc_initialstartutil.cpp"
