pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Monitor

Item {
    id: root

    required property MonitorController controller

    signal closeWindowRequested()

    property string activeSection: controller.initialPage

    readonly property var menus: [
        {
            title: qsTr("File"),
            items: [
                {
                    label: qsTr("Refresh Now"),
                    shortcut: "Ctrl+R",
                    action: function () { root.controller.refreshNow() }
                },
                {
                    label: root.controller.paused ? qsTr("Resume Updates") : qsTr("Pause Updates"),
                    shortcut: "Ctrl+P",
                    action: function () { root.controller.togglePaused() }
                },
                { separator: true },
                {
                    label: qsTr("Quit"),
                    shortcut: "Ctrl+Q",
                    action: function () { root.closeWindowRequested() }
                }
            ]
        },
        {
            title: qsTr("View"),
            items: [
                {
                    label: qsTr("Resources"),
                    shortcut: "Ctrl+1",
                    action: function () { root.activeSection = "resources" }
                },
                {
                    label: qsTr("Processes"),
                    shortcut: "Ctrl+2",
                    action: function () { root.activeSection = "processes" }
                },
                {
                    label: qsTr("File Systems"),
                    shortcut: "Ctrl+3",
                    action: function () { root.activeSection = "filesystems" }
                },
                { separator: true },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function () { FreesbeeTheme.setDark(!Theme.dark) }
                }
            ]
        },
        {
            title: qsTr("Help"),
            items: [
                {
                    label: qsTr("About System Monitor"),
                    action: function () { aboutDialog.open() }
                }
            ]
        }
    ]

    Shortcut {
        sequence: "Ctrl+1"
        onActivated: root.activeSection = "resources"
    }
    Shortcut {
        sequence: "Ctrl+2"
        onActivated: root.activeSection = "processes"
    }
    Shortcut {
        sequence: "Ctrl+3"
        onActivated: root.activeSection = "filesystems"
    }
    Shortcut {
        sequence: "Ctrl+R"
        onActivated: root.controller.refreshNow()
    }
    Shortcut {
        sequence: "Ctrl+P"
        onActivated: root.controller.togglePaused()
    }
    Shortcut {
        sequence: "Ctrl+F"
        onActivated: {
            root.activeSection = "processes"
            processesView.focusSearch()
        }
    }
    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: root.closeWindowRequested()
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ── Left Sidebar ──────────────────────────────────────────────────────
        Rectangle {
            Layout.preferredWidth: 214
            Layout.fillHeight: true
            color: Theme.panel

            // Right border
            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: 1
                color: Theme.border
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 13
                anchors.topMargin: 14
                anchors.bottomMargin: 14
                spacing: 4

                Repeater {
                    model: [
                        { key: "resources",   label: qsTr("Resources"),    icon: Icons.pulse },
                        { key: "processes",   label: qsTr("Processes"),    icon: Icons.listBullets },
                        { key: "filesystems", label: qsTr("File Systems"), icon: Icons.hardDrive }
                    ]

                    delegate: Rectangle {
                        id: navItem
                        required property var modelData
                        readonly property bool active: root.activeSection === modelData.key

                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        radius: Theme.radiusMd
                        color: active ? Theme.surfaceVariant
                             : navHover.hovered ? Theme.hover : "transparent"

                        Behavior on color { ColorAnimation { duration: Theme.durationFast } }

                        Rectangle {
                            visible: navItem.active
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            width: 3
                            height: 20
                            radius: 2
                            color: Theme.primary
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 10
                            spacing: 10

                            Icon {
                                name: navItem.modelData.icon
                                size: 16
                                color: navItem.active ? Theme.primary : Theme.textSecondary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: navItem.modelData.label
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                font.weight: navItem.active ? Font.DemiBold : Font.Medium
                                color: navItem.active ? Theme.primary : Theme.textSecondary
                            }
                        }

                        HoverHandler {
                            id: navHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.activeSection = navItem.modelData.key
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                Divider { Layout.fillWidth: true }

                // ── Host summary footer ───────────────────────────────────────
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    Layout.leftMargin: 4
                    Layout.rightMargin: 4
                    spacing: 4

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.hostname
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.osRelease
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        color: Theme.textSecondary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.cpuModel
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        spacing: 6

                        Text {
                            text: qsTr("Uptime")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            color: Theme.textDisabled
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            text: root.controller.uptimeText
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 11
                            color: Theme.textSecondary
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            text: qsTr("Processes")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            color: Theme.textDisabled
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            text: root.controller.jailCount > 0
                                ? qsTr("%1 · %2 jails").arg(root.controller.processCount).arg(root.controller.jailCount)
                                : String(root.controller.processCount)
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 11
                            color: Theme.textSecondary
                        }
                    }
                }
            }
        }

        // ── Main Content Area ─────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background

            StackLayout {
                anchors.fill: parent
                currentIndex: root.activeSection === "processes" ? 1
                            : root.activeSection === "filesystems" ? 2
                            : 0

                ResourcesView {
                    controller: root.controller
                    onOpenFileSystemsRequested: root.activeSection = "filesystems"
                }

                ProcessesView {
                    id: processesView
                    controller: root.controller
                }

                FileSystemsView {
                    controller: root.controller
                }
            }
        }
    }

    AboutDialog {
        id: aboutDialog
        appVersion: root.controller.appVersion
        onOpenUrlRequested: function (url) { root.controller.openExternalUrl(url) }
    }
}
