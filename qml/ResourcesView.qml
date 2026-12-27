pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Monitor

Flickable {
    id: root

    required property MonitorController controller
    signal openFileSystemsRequested()

    readonly property color arcColor: Theme.dark ? "#38BDF8" : "#0284C7"
    readonly property color wiredColor: Theme.dark ? "#818CF8" : "#6366F1"
    readonly property color netDownColor: Theme.dark ? "#38BDF8" : "#0284C7"
    readonly property color netUpColor: Theme.dark ? "#F5B700" : "#D97706"
    readonly property color gridColor: Theme.dark ? "#243142" : "#ECEFF3"

    clip: true
    contentWidth: width
    contentHeight: Math.max(height, contentCol.implicitHeight + 36)
    boundsBehavior: Flickable.StopAtBounds

    ColumnLayout {
        id: contentCol
        x: 20
        y: 16
        width: root.width - 40
        spacing: 14

        // ── Header ────────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Resources")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Badge {
                visible: root.controller.demoMode
                pill: true
                text: qsTr("Demo")
                colorScheme: Badge.Color.Primary
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
                color: root.controller.paused ? Theme.textDisabled : Theme.success
            }

            Text {
                text: root.controller.paused ? qsTr("Paused") : qsTr("Live · 1s")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                color: Theme.textSecondary
            }

            Button {
                text: root.controller.paused ? qsTr("Resume") : qsTr("Pause")
                iconName: root.controller.paused ? Icons.play : Icons.pause
                variant: Button.Variant.Neutral
                size: Button.Size.Sm
                onClicked: root.controller.togglePaused()
            }
        }

        // ── Card 1: CPU ───────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 208
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        text: qsTr("CPU")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        color: Theme.textSecondary
                    }

                    Text {
                        text: root.controller.cpuPercentText
                        textFormat: Text.PlainText
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 18
                        font.weight: Font.Bold
                        color: Theme.primary
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: qsTr("Load  %1").arg(root.controller.loadAverageText)
                        textFormat: Text.PlainText
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 18

                    // Left: 60s CPU chart
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 360
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 6

                            ColumnLayout {
                                Layout.fillHeight: true
                                Layout.preferredWidth: 30
                                spacing: 0

                                Text {
                                    text: "100%"
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    color: Theme.textDisabled
                                }
                                Item { Layout.fillHeight: true }
                                Text {
                                    text: "50%"
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    color: Theme.textDisabled
                                }
                                Item { Layout.fillHeight: true }
                                Text {
                                    text: "0%"
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    color: Theme.textDisabled
                                }
                            }

                            SparklineItem {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                primaryValues: root.controller.cpuHistory
                                secondaryValues: root.controller.cpuSystemHistory
                                maxValue: 100.0
                                autoScale: false
                                primaryColor: Theme.primary
                                secondaryColor: Theme.textDisabled
                                gridColor: root.gridColor
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 36

                            Text {
                                text: qsTr("60s ago")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                color: Theme.textDisabled
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: qsTr("now")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                color: Theme.textDisabled
                            }
                        }
                    }

                    // Right: Per-core bars (2 columns up to 8 cores, 4 columns above 8, scrollable if > 16)
                    ColumnLayout {
                        readonly property int coreCols: root.controller.perCoreUsage.length > 8 ? 4 : 2
                        Layout.preferredWidth: coreCols > 2 ? 292 : 210
                        Layout.fillHeight: true
                        spacing: 6

                        Text {
                            text: qsTr("Per-core")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            color: Theme.textDisabled
                        }

                        Flickable {
                            id: coreFlick
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            contentWidth: width
                            contentHeight: coreGrid.implicitHeight
                            boundsBehavior: Flickable.StopAtBounds

                            GridLayout {
                                id: coreGrid
                                width: coreFlick.width
                                columns: root.controller.perCoreUsage.length > 8 ? 4 : 2
                                columnSpacing: root.controller.perCoreUsage.length > 8 ? 10 : 12
                                rowSpacing: 6

                                Repeater {
                                    model: root.controller.perCoreUsage

                                    delegate: ColumnLayout {
                                        id: coreCell
                                        required property var modelData
                                        Layout.fillWidth: true
                                        spacing: 3

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Text {
                                                text: String(coreCell.modelData.label)
                                                textFormat: Text.PlainText
                                                font.family: Theme.fontFamilyMono
                                                font.pixelSize: 10
                                                color: Theme.textSecondary
                                            }
                                            Item { Layout.fillWidth: true }
                                            Text {
                                                text: String(coreCell.modelData.percentText)
                                                textFormat: Text.PlainText
                                                font.family: Theme.fontFamilyMono
                                                font.pixelSize: 10
                                                color: Theme.textPrimary
                                            }
                                        }

                                        Rectangle {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 5
                                            radius: 2
                                            color: Theme.surfaceVariant

                                            Rectangle {
                                                anchors.left: parent.left
                                                anchors.top: parent.top
                                                anchors.bottom: parent.bottom
                                                width: Math.max(3, parent.width * Math.min(1.0, Math.max(0.0, Number(coreCell.modelData.percent) / 100.0)))
                                                radius: 2
                                                color: Theme.primary
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // ── Card 2: Memory & ZFS ARC ──────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 122
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        text: qsTr("Memory")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        color: Theme.textSecondary
                    }

                    Text {
                        text: root.controller.memorySummaryText
                        textFormat: Text.PlainText
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 15
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: qsTr("Swap  %1").arg(root.controller.swapSummaryText)
                        textFormat: Text.PlainText
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }
                }

                // Segmented bar: Active + ZFS ARC + Wired + Free
                Rectangle {
                    id: memBarTrack
                    Layout.fillWidth: true
                    Layout.preferredHeight: 14
                    radius: 7
                    color: Theme.surfaceVariant

                    Row {
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 2

                        Rectangle {
                            width: Math.max(0, (memBarTrack.width - 4) * root.controller.activeFraction)
                            height: parent.height
                            radius: 5
                            color: Theme.primary
                        }

                        Rectangle {
                            visible: root.controller.hasZfsArc && root.controller.zfsArcFraction > 0.001
                            width: visible ? Math.max(4, (memBarTrack.width - 4) * root.controller.zfsArcFraction) : 0
                            height: parent.height
                            radius: 4
                            color: root.arcColor
                        }

                        Rectangle {
                            visible: root.controller.wiredFraction > 0.001
                            width: visible ? Math.max(4, (memBarTrack.width - 4) * root.controller.wiredFraction) : 0
                            height: parent.height
                            radius: 4
                            color: root.wiredColor
                        }
                    }
                }

                // Legend row
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 24

                    // Active
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 9
                            Layout.preferredHeight: 9
                            radius: 5
                            color: Theme.primary
                            Layout.alignment: Qt.AlignTop
                            Layout.topMargin: 4
                        }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: qsTr("Active")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                color: Theme.textSecondary
                            }
                            Text {
                                text: root.controller.activeText
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // ZFS ARC
                    RowLayout {
                        visible: root.controller.hasZfsArc
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 9
                            Layout.preferredHeight: 9
                            radius: 5
                            color: root.arcColor
                            Layout.alignment: Qt.AlignTop
                            Layout.topMargin: 4
                        }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: qsTr("ZFS ARC")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                color: Theme.textSecondary
                            }
                            Text {
                                text: root.controller.zfsArcText
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // Wired / Kernel
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 9
                            Layout.preferredHeight: 9
                            radius: 5
                            color: root.wiredColor
                            Layout.alignment: Qt.AlignTop
                            Layout.topMargin: 4
                        }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: qsTr("Wired")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                color: Theme.textSecondary
                            }
                            Text {
                                text: root.controller.wiredText
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // Free / Available
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 9
                            Layout.preferredHeight: 9
                            radius: 5
                            color: Theme.borderStrong
                            Layout.alignment: Qt.AlignTop
                            Layout.topMargin: 4
                        }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: qsTr("Free")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                color: Theme.textSecondary
                            }
                            Text {
                                text: root.controller.freeText
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        // ── Bottom Row: Network & File Systems ────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 184
            spacing: 14

            // Card 3: Network
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 100
                radius: Theme.radiusLg
                color: Theme.surface
                border.color: Theme.border
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: qsTr("Network")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                            color: Theme.textSecondary
                        }

                        Badge {
                            text: root.controller.networkInterface
                            colorScheme: Badge.Color.Default
                        }

                        Item { Layout.fillWidth: true }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        Text {
                            text: "↓ " + root.controller.networkRxRateText
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            color: root.netDownColor
                        }

                        Text {
                            text: "↑ " + root.controller.networkTxRateText
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            color: root.netUpColor
                        }

                        Item { Layout.fillWidth: true }
                    }

                    SparklineItem {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        primaryValues: root.controller.networkRxHistory
                        secondaryValues: root.controller.networkTxHistory
                        maxValue: 64.0
                        autoScale: true
                        primaryColor: root.netDownColor
                        secondaryColor: root.netUpColor
                        gridColor: root.gridColor
                    }
                }
            }

            // Card 4: File Systems summary
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 100
                radius: Theme.radiusLg
                color: Theme.surface
                border.color: Theme.border
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: qsTr("File Systems")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                            color: Theme.textSecondary
                        }

                        Badge {
                            visible: root.controller.hasZfsFileSystem
                            text: "ZFS"
                            colorScheme: Badge.Color.Default
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            text: qsTr("View all")
                            variant: Button.Variant.Ghost
                            size: Button.Size.Sm
                            onClicked: root.openFileSystemsRequested()
                        }
                    }

                    Repeater {
                        model: root.controller.summaryFileSystems

                        delegate: ColumnLayout {
                            id: fsRow
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: String(fsRow.modelData.source)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }

                                Text {
                                    text: String(fsRow.modelData.usageSummary)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    color: Theme.textSecondary
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 6
                                radius: 3
                                color: Theme.surfaceVariant

                                Rectangle {
                                    anchors.left: parent.left
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    width: Math.max(4, parent.width * Number(fsRow.modelData.usedFraction))
                                    radius: 3
                                    color: Number(fsRow.modelData.usedFraction) >= 0.85 ? Theme.error
                                         : Number(fsRow.modelData.usedFraction) >= 0.65 ? Theme.primary
                                         : root.arcColor
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}
