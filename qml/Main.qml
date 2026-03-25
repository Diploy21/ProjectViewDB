import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import ProjectDB 1.0

ApplicationWindow {
    id: window

    visible: true
    width:  1280
    height: 800
    minimumWidth:  900
    minimumHeight: 600
    title: "Project Database"
    color: Style.bg

    property alias snackText: snackLabel.text

    Connections {
        target: Backend
        function onErrorOccurred(op, msg) {
            snackLabel.text = "⚠  " + op + ": " + msg
            snackBar.visible = true
            snackTimer.restart()
        }
        function onInfoMessage(msg) {
            if (msg.startsWith("[Error]")) return
            snackLabel.text = msg
            snackBar.visible = true
            snackTimer.restart()
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ConnectionBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
        }
        RowLayout {
            Layout.fillWidth:  true
            Layout.fillHeight: true
            spacing: 0

            ProjectTree {
                id: projectTree
                Layout.preferredWidth: 300
                Layout.fillHeight: true

                Rectangle {
                    anchors { top: parent.top; bottom: parent.bottom; right: parent.right }
                    width: 1; color: Style.border
                }

                onProjectSelected: function(id, des, sd, ed, cmt, pid, dep) {
                    editor.loadProject(id, des, sd, ed, cmt, pid, dep)

                    if (tabBar.currentIndex !== 0) tabBar.currentIndex = 0
                }
            }

            ResizeHandle {
                target: projectTree
                minWidth: 180
                maxWidth: 500
            }

            ColumnLayout {
                Layout.fillWidth:  true
                Layout.fillHeight: true
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    height: Style.headerH
                    color: Style.surfaceHigh

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width; height: 1
                        color: Style.border
                    }

                    RowLayout {
                        anchors { fill: parent; leftMargin: Style.padding }
                        spacing: 0

                        TabButton2 { id: editorTab;  text: "Редактор";  index: 0; bar: tabBar }

                        Item { Layout.fillWidth: true }
                    }


                    QtObject {
                        id: tabBar
                        property int currentIndex: 0
                    }
                }


                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: tabBar.currentIndex


                    ProjectEditor {
                        id: editor
                        clip: true
                    }
                }
            }
        }


        StatusBar {
            Layout.fillWidth: true
        }
    }


    Rectangle {
        id: snackBar
        anchors { bottom: parent.bottom; bottomMargin: 36; horizontalCenter: parent.horizontalCenter }
        width: Math.min(snackLabel.implicitWidth + 40, window.width - 60)
        height: 40
        radius: Style.radiusLg
        color: Style.surfaceHigh
        border.color: Style.border; border.width: 1
        visible: false
        z: 999

        layer.enabled: true
        layer.effect: null

        Text {
            id: snackLabel
            anchors.centerIn: parent
            color: Style.textPrimary
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            elide: Text.ElideRight
        }

        Timer {
            id: snackTimer
            interval: 4000
            onTriggered: snackBar.visible = false
        }

        MouseArea {
            anchors.fill: parent
            onClicked: snackBar.visible = false
        }

        Behavior on opacity {
            NumberAnimation { duration: 200 }
        }
    }


    component TabButton2: Rectangle {
        id: tb
        property string text: ""
        property int    index: 0
        property var    bar

        width: 90; height: Style.headerH
        color: "transparent"

        Text {
            anchors.centerIn: parent
            text: tb.text
            color: tb.bar.currentIndex === tb.index ? Style.textPrimary : Style.textDim
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            font.weight: tb.bar.currentIndex === tb.index ? Font.DemiBold : Font.Normal
            Behavior on color { ColorAnimation { duration: 120 } }
        }


        Rectangle {
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            height: 2
            color: Style.accent
            visible: tb.bar.currentIndex === tb.index
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: tb.bar.currentIndex = tb.index
        }
    }


    component ResizeHandle: Rectangle {
        id: rh
        property var  target
        property real minWidth: 150
        property real maxWidth: 600

        width: 6; z: 10
        color: resizeDrag.containsMouse ? Style.accent : "transparent"
        Behavior on color { ColorAnimation { duration: 120 } }

        MouseArea {
            id: resizeDrag
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.SizeHorCursor
            property real startX: 0
            property real startW: 0

            onPressed: function(e) {
                startX = e.x
                startW = rh.target.width
            }
            onPositionChanged: function(e) {
                if (pressed) {
                    const newW = startW + (e.x - startX)
                    rh.target.Layout.preferredWidth =
                        Math.max(rh.minWidth, Math.min(rh.maxWidth, newW))
                }
            }
        }
    }
}
