import QtQuick
import QtQuick.Layouts

Rectangle {
    height: 26
    color: Style.surfaceHigh

    Rectangle {
        anchors.top: parent.top
        width: parent.width; height: 1
        color: Style.border
    }

    RowLayout {
        anchors { fill: parent; leftMargin: Style.padding; rightMargin: Style.padding }
        spacing: 16


        Rectangle {
            width: 6; height: 6; radius: 3
            color: Backend.connected ? Style.success : Style.textDim
            Behavior on color { ColorAnimation { duration: 400 } }

            SequentialAnimation on opacity {
                running: Backend.connected
                loops:   Animation.Infinite
                NumberAnimation { to: 0.3; duration: 1200; easing.type: Easing.InOutSine }
                NumberAnimation { to: 1.0; duration: 1200; easing.type: Easing.InOutSine }
            }
        }

        Text {
            text: Backend.statusMessage || "Готово"
            color: Style.textDim
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Text {
            text: Qt.formatDateTime(new Date(), "yyyy-MM-dd  hh:mm")
            color: Style.textDim
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily

            Timer {
                interval: 30000; running: true; repeat: true
                onTriggered: parent.text = Qt.formatDateTime(new Date(), "yyyy-MM-dd  hh:mm")
            }
        }
    }
}
