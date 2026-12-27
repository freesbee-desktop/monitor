pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Monitor

FreesbeeWindow {
    id: window

    required property MonitorController controller

    width: 940
    height: 620
    minimumWidth: 720
    minimumHeight: 480
    visible: true
    title: qsTr("System Monitor")
    appName: qsTr("System Monitor")
    helpPage: "monitor"
    menus: view.menus

    Component.onCompleted: {
        if (window.controller.startDark)
            Theme.dark = true
    }

    MonitorView {
        id: view
        anchors.fill: parent
        controller: window.controller
        onCloseWindowRequested: window.close()
    }
}
