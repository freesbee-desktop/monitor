pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Monitor

Item {
    id: root

    required property MonitorController controller

    property var selectedProcess: null
    property bool pendingForceQuit: false

    function focusSearch() {
        searchField.forceActiveFocus()
    }

    function syncSelectedProcess() {
        if (!selectedProcess)
            return
        // Match the start time too: a PID that was reused belongs to another
        // process, and the selection must not move to it.
        const targetPid = selectedProcess.pid
        const targetStart = selectedProcess.startTime
        const list = controller.processes
        for (let i = 0; i < list.length; ++i) {
            if (list[i].pid === targetPid && list[i].startTime === targetStart) {
                selectedProcess = list[i]
                return
            }
        }
        selectedProcess = null
        // The process exited: a confirmation for it has nothing left to act on.
        if (confirmDialog.visible)
            confirmDialog.close()
    }

    Connections {
        target: root.controller
        function onProcessesChanged() {
            root.syncSelectedProcess()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 12

        // ── Header Bar ────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Processes")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Badge {
                pill: true
                text: String(root.controller.processes.length)
                colorScheme: Badge.Color.Default
            }

            Item { Layout.fillWidth: true }

            SearchInput {
                id: searchField
                Layout.preferredWidth: 230
                placeholder: qsTr("Filter name, PID, jail…")
                text: root.controller.processFilter
                onTextChanged: root.controller.processFilter = text
                onCleared: root.controller.processFilter = ""
            }

            SegmentedControl {
                model: [qsTr("My Processes"), qsTr("All")]
                currentIndex: root.controller.showOnlyMyProcesses ? 0 : 1
                onSelectionChanged: function (idx) {
                    root.controller.showOnlyMyProcesses = (idx === 0)
                }
            }
        }

        // ── Status Banner (signal result) ─────────────────────────────────────
        Rectangle {
            visible: root.controller.statusMessage !== ""
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            radius: Theme.radiusMd
            color: root.controller.statusIsError ? Theme.errorSubtle : Theme.surfaceVariant
            border.color: root.controller.statusIsError ? Theme.error : Theme.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 8
                spacing: 8

                Icon {
                    name: root.controller.statusIsError ? Icons.warningCircle : Icons.checkCircle
                    size: 16
                    color: root.controller.statusIsError ? Theme.error : Theme.success
                }

                Text {
                    Layout.fillWidth: true
                    text: root.controller.statusMessage
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }

                Button {
                    iconName: Icons.x
                    iconOnly: true
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: root.controller.clearStatusMessage()
                }
            }
        }

        // ── Process Table Card ────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Column Header Row
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    color: Theme.surface

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 8

                        // Process Name (sortable)
                        Item {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 180
                            Layout.fillHeight: true

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.controller.sortColumn === "name"
                                    ? qsTr("Process") + (root.controller.sortDescending ? " ↓" : " ↑")
                                    : qsTr("Process")
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: root.controller.sortColumn === "name" ? Theme.primary : Theme.textDisabled
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.setSortColumn("name")
                            }
                        }

                        // User
                        Text {
                            Layout.preferredWidth: 76
                            text: qsTr("User")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }

                        // Jail
                        Text {
                            Layout.preferredWidth: 108
                            text: qsTr("Jail")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }

                        // CPU % (sortable)
                        Item {
                            Layout.preferredWidth: 74
                            Layout.fillHeight: true

                            Text {
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.controller.sortColumn === "cpu"
                                    ? qsTr("CPU %") + (root.controller.sortDescending ? " ↓" : " ↑")
                                    : qsTr("CPU %")
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: root.controller.sortColumn === "cpu" ? Theme.primary : Theme.textDisabled
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.setSortColumn("cpu")
                            }
                        }

                        // Memory (sortable)
                        Item {
                            Layout.preferredWidth: 88
                            Layout.fillHeight: true

                            Text {
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.controller.sortColumn === "memory"
                                    ? qsTr("Memory") + (root.controller.sortDescending ? " ↓" : " ↑")
                                    : qsTr("Memory")
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: root.controller.sortColumn === "memory" ? Theme.primary : Theme.textDisabled
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.setSortColumn("memory")
                            }
                        }

                        // PID (sortable)
                        Item {
                            Layout.preferredWidth: 64
                            Layout.fillHeight: true

                            Text {
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.controller.sortColumn === "pid"
                                    ? qsTr("PID") + (root.controller.sortDescending ? " ↓" : " ↑")
                                    : qsTr("PID")
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: root.controller.sortColumn === "pid" ? Theme.primary : Theme.textDisabled
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.setSortColumn("pid")
                            }
                        }
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: Theme.border
                    }
                }

                // Scrollable Process Rows
                ListView {
                    id: procList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    topMargin: 4
                    bottomMargin: 4
                    model: root.controller.processes
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        id: procRow
                        required property var modelData
                        required property int index

                        readonly property bool selected: root.selectedProcess !== null
                            && root.selectedProcess.pid === modelData.pid

                        width: procList.width
                        height: 38

                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 6
                            anchors.topMargin: 1
                            anchors.bottomMargin: 1
                            radius: Theme.radiusSm
                            color: procRow.selected
                                ? Theme.primarySubtle
                                : rowHover.hovered ? Theme.hover : "transparent"
                            border.color: procRow.selected ? Theme.primary : "transparent"
                            border.width: procRow.selected ? 1 : 0
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 14
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 180
                                text: String(procRow.modelData.name)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                font.weight: procRow.selected ? Font.DemiBold : Font.Medium
                                color: procRow.modelData.owned ? Theme.textPrimary : Theme.textSecondary
                            }

                            Text {
                                Layout.preferredWidth: 76
                                text: String(procRow.modelData.user)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }

                            Item {
                                Layout.preferredWidth: 108
                                Layout.fillHeight: true

                                Rectangle {
                                    visible: Boolean(procRow.modelData.inJail)
                                    anchors.left: parent.left
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: Math.min(parent.width, jailLabel.implicitWidth + 12)
                                    height: 20
                                    radius: 4
                                    color: Theme.dark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.16) : Theme.infoSubtle

                                    Text {
                                        id: jailLabel
                                        anchors.centerIn: parent
                                        width: Math.min(implicitWidth, parent.width - 10)
                                        text: String(procRow.modelData.jailName)
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.fontFamilyMono
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: Theme.dark ? "#7DD3FC" : "#0369A1"
                                    }
                                }

                                Text {
                                    visible: !Boolean(procRow.modelData.inJail)
                                    anchors.left: parent.left
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: String(procRow.modelData.jailName)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    color: Theme.textDisabled
                                }
                            }

                            Text {
                                Layout.preferredWidth: 74
                                horizontalAlignment: Text.AlignRight
                                text: String(procRow.modelData.cpuText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                font.weight: Number(procRow.modelData.cpuPercent) >= 5.0 ? Font.DemiBold : Font.Normal
                                color: Number(procRow.modelData.cpuPercent) >= 5.0 ? Theme.primary : Theme.textPrimary
                            }

                            Text {
                                Layout.preferredWidth: 88
                                horizontalAlignment: Text.AlignRight
                                text: String(procRow.modelData.memoryText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                color: Theme.textPrimary
                            }

                            Text {
                                Layout.preferredWidth: 64
                                horizontalAlignment: Text.AlignRight
                                text: String(procRow.modelData.pid)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                color: Theme.textDisabled
                            }
                        }

                        HoverHandler {
                            id: rowHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectedProcess = procRow.modelData
                        }
                    }
                }
            }
        }

        // ── Bottom Process Action Bar ─────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: {
                        if (!root.selectedProcess)
                            return qsTr("Select a process to view details or stop it.")
                        const p = root.selectedProcess
                        const detail = qsTr("%1 (PID %2) · %3 threads · %4")
                            .arg(String(p.name))
                            .arg(String(p.pid))
                            .arg(String(p.threads))
                            .arg(String(p.state))
                        return p.owned ? detail : detail + " · " + qsTr("owned by %1").arg(String(p.user))
                    }
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textSecondary
                }

                Button {
                    text: qsTr("End Process")
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    enabled: root.selectedProcess !== null && Boolean(root.selectedProcess.owned)
                    onClicked: {
                        root.pendingForceQuit = false
                        confirmDialog.open()
                    }
                }

                Button {
                    text: qsTr("Force Quit")
                    variant: Button.Variant.Danger
                    size: Button.Size.Sm
                    enabled: root.selectedProcess !== null && Boolean(root.selectedProcess.owned)
                    onClicked: {
                        root.pendingForceQuit = true
                        confirmDialog.open()
                    }
                }
            }
        }
    }

    // ── Signal Confirmation Dialog ────────────────────────────────────────────
    Dialog {
        id: confirmDialog
        title: root.pendingForceQuit ? qsTr("Force Quit Process?") : qsTr("End Process?")
        preferredWidth: 380

        ColumnLayout {
            width: parent.width
            spacing: 10

            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: {
                    if (!root.selectedProcess)
                        return ""
                    const name = String(root.selectedProcess.name)
                    const pid = String(root.selectedProcess.pid)
                    if (root.pendingForceQuit)
                        return qsTr("Immediately terminate \"%1\" (PID %2) with SIGKILL? Unsaved data may be lost.").arg(name).arg(pid)
                    return qsTr("Ask \"%1\" (PID %2) to quit gracefully with SIGTERM?").arg(name).arg(pid)
                }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textSecondary
            }
        }

        footer: Row {
            spacing: Theme.sp2

            Button {
                text: qsTr("Cancel")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: confirmDialog.close()
            }

            Button {
                text: root.pendingForceQuit ? qsTr("Force Quit") : qsTr("End Process")
                variant: root.pendingForceQuit ? Button.Variant.Danger : Button.Variant.Filled
                size: Button.Size.Sm
                onClicked: {
                    if (root.selectedProcess) {
                        const pid = Number(root.selectedProcess.pid)
                        const startTime = Number(root.selectedProcess.startTime)
                        if (root.pendingForceQuit)
                            root.controller.forceQuitProcess(pid, startTime)
                        else
                            root.controller.endProcess(pid, startTime)
                    }
                    confirmDialog.close()
                }
            }
        }
    }
}
