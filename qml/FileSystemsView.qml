pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Monitor

Item {
    id: root

    required property MonitorController controller
    readonly property color barNormalColor: Theme.dark ? "#38BDF8" : "#0284C7"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("File Systems")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Badge {
                pill: true
                text: String(root.controller.fileSystems.length)
                colorScheme: Badge.Color.Default
            }

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Refresh")
                iconName: Icons.arrowClockwise
                variant: Button.Variant.Neutral
                size: Button.Size.Sm
                onClicked: root.controller.refreshNow()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ListView {
                id: fsList
                anchors.fill: parent
                anchors.margins: 8
                spacing: 6
                model: root.controller.fileSystems
                boundsBehavior: Flickable.StopAtBounds

                delegate: Rectangle {
                    id: fsCard
                    required property var modelData

                    width: fsList.width
                    height: 76
                    radius: Theme.radiusMd
                    color: Theme.surfaceVariant

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        anchors.topMargin: 10
                        anchors.bottomMargin: 10
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                text: String(fsCard.modelData.source)
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: Theme.textSm
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }

                            Badge {
                                text: String(fsCard.modelData.fsType)
                                colorScheme: Badge.Color.Default
                            }

                            Text {
                                text: String(fsCard.modelData.percentText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: Theme.textSm
                                font.weight: Font.Bold
                                color: Number(fsCard.modelData.usedFraction) >= 0.85 ? Theme.error : Theme.textPrimary
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 6
                            radius: 3
                            color: Theme.surface

                            Rectangle {
                                anchors.left: parent.left
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                width: Math.max(4, parent.width * Number(fsCard.modelData.usedFraction))
                                radius: 3
                                color: Number(fsCard.modelData.usedFraction) >= 0.85 ? Theme.error
                                     : Number(fsCard.modelData.usedFraction) >= 0.65 ? Theme.primary
                                     : root.barNormalColor
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Text {
                                Layout.fillWidth: true
                                text: String(fsCard.modelData.mountPoint)
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }

                            Text {
                                text: qsTr("%1 used · %2 available · %3 total")
                                    .arg(String(fsCard.modelData.usedText))
                                    .arg(String(fsCard.modelData.availableText))
                                    .arg(String(fsCard.modelData.totalText))
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }
                        }
                    }
                }
            }
        }
    }
}
