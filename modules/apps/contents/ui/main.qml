// SPDX-FileCopyrightText: 2026 Parch Linux
//
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import org.kde.plasmasetup.components as PlasmaSetupComponents
import org.kde.plasmasetup.appsutil as AppsUtil

PlasmaSetupComponents.SetupModule {
    id: root

    cardWidth: Math.min(Kirigami.Units.gridUnit * 34, root.contentItem.width - Kirigami.Units.gridUnit * 2)

    nextEnabled: !AppsUtil.AppsUtil.isBusy

    property var selectedApps: ({})

    readonly property var appCatalog: [
        {
            category: i18n("Web Browsers"),
            apps: [
                { id: "org.mozilla.firefox", name: "Firefox", desc: i18n("Fast, private and open-source browser"), icon: "firefox" },
                { id: "com.brave.Browser", name: "Brave", desc: i18n("Privacy-focused browser with built-in ad blocker"), icon: "brave-browser" },
                { id: "com.google.Chrome", name: "Google Chrome", desc: i18n("Fast, secure web browser by Google"), icon: "google-chrome" }
            ]
        },
        {
            category: i18n("Productivity & Notes"),
            apps: [
                { id: "org.libreoffice.LibreOffice", name: "LibreOffice", desc: i18n("Powerful free office suite"), icon: "libreoffice-main" },
                { id: "md.obsidian.Obsidian", name: "Obsidian", desc: i18n("Extensible markdown knowledge base"), icon: "obsidian" }
            ]
        },
        {
            category: i18n("Communication"),
            apps: [
                { id: "org.telegram.desktop", name: "Telegram Desktop", desc: i18n("Fast and secure messaging app"), icon: "telegram" },
                { id: "com.discordapp.Discord", name: "Discord", desc: i18n("All-in-one voice and text chat"), icon: "discord" }
            ]
        },
        {
            category: i18n("Development"),
            apps: [
                { id: "com.visualstudio.code", name: "Visual Studio Code", desc: i18n("Code editing redefined"), icon: "code" },
                { id: "com.vscodium.codium", name: "VSCodium", desc: i18n("Community-driven binary distribution of VS Code"), icon: "vscodium" }
            ]
        },
        {
            category: i18n("Media"),
            apps: [
                { id: "org.videolan.VLC", name: "VLC Media Player", desc: i18n("Plays most multimedia files"), icon: "vlc" },
                { id: "com.spotify.Client", name: "Spotify", desc: i18n("Music and podcast streaming"), icon: "spotify" }
            ]
        }
    ]

    function onPageActivated(): void {
        // Refresh installation statuses
    }

    function toggleAppSelection(appId) {
        var copy = Object.assign({}, selectedApps);
        if (copy[appId]) {
            delete copy[appId];
        } else {
            copy[appId] = true;
        }
        selectedApps = copy;
    }

    function startInstallation(): void {
        var list = Object.keys(selectedApps);
        if (list.length > 0) {
            AppsUtil.AppsUtil.installApps(list);
        }
    }

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: root.cardWidth
            text: i18n("Select popular applications to install via Flatpak in Parch Linux.")
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
        }

        ScrollView {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.maximumWidth: root.cardWidth
            clip: true

            ColumnLayout {
                width: parent.width
                spacing: Kirigami.Units.mediumSpacing

                Repeater {
                    model: root.appCatalog
                    delegate: ColumnLayout {
                        id: catDelegate
                        required property var modelData

                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Heading {
                            level: 4
                            text: catDelegate.modelData.category
                            Layout.topMargin: Kirigami.Units.smallSpacing
                        }

                        FormCard.FormCard {
                            Layout.fillWidth: true

                            Repeater {
                                model: catDelegate.modelData.apps
                                delegate: FormCard.FormCheckDelegate {
                                    id: itemDelegate
                                    required property var modelData

                                    text: itemDelegate.modelData.name
                                    description: itemDelegate.modelData.desc
                                    icon.name: itemDelegate.modelData.icon

                                    readonly property string appId: itemDelegate.modelData.id
                                    readonly property bool isInstalled: AppsUtil.AppsUtil.isAppInstalled(appId)

                                    checked: isInstalled || Boolean(root.selectedApps[appId])
                                    enabled: !isInstalled && !AppsUtil.AppsUtil.isBusy

                                    onToggled: {
                                        if (!isInstalled) {
                                            root.toggleAppSelection(appId);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Action and Progress bar
        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: root.cardWidth
            Layout.alignment: Qt.AlignHCenter
            spacing: Kirigami.Units.smallSpacing

            ProgressBar {
                Layout.fillWidth: true
                indeterminate: true
                visible: AppsUtil.AppsUtil.isBusy
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                visible: AppsUtil.AppsUtil.isBusy
                text: i18nc("%1 is application name", "Installing %1...", AppsUtil.AppsUtil.currentInstallingApp)
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                text: i18n("Install Selected Applications")
                icon.name: "system-software-install"
                enabled: Object.keys(root.selectedApps).length > 0 && !AppsUtil.AppsUtil.isBusy
                visible: Object.keys(root.selectedApps).length > 0 && !AppsUtil.AppsUtil.isBusy
                onClicked: root.startInstallation()
            }
        }
    }
}
