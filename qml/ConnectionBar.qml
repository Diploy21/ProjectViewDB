import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

import ProjectDB 1.0

Rectangle {
    id: root
    height: 56
    width: parent.width
    color: Style.surface
    radius: 0

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width; height: 1
        color: Style.border
    }

    RowLayout {
        anchors {
            fill: parent;
            leftMargin: Style.paddingLg;
            rightMargin: Style.paddingLg
        }
        spacing: 10

        Text {
            text: "Project DB View"
            color: Style.textSec
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            font.letterSpacing: 1.5
            font.capitalization: Font.AllUppercase
        }
        Rectangle { width: 1; height: 28; color: Style.border }
        DbField { id: hostField;   placeholderText: "Host";     text: "localhost"; Layout.preferredWidth: 140 }
        DbField { id: portField;   placeholderText: "Port";     text: "5432";      Layout.preferredWidth: 70  }
        DbField { id: dbField;     placeholderText: "Database"; text: "postgres";  Layout.preferredWidth: 130 }
        DbField { id: userField;   placeholderText: "User";     text: "postgres";  Layout.preferredWidth: 100 }
        DbField { id: passField;   placeholderText: "Password"; echoMode: TextInput.Password; Layout.preferredWidth: 110 }
        Item { Layout.fillWidth: true }
        ToolButton {
            text: "Импорт из JSON"
            visible: Backend.connected
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            contentItem: RowLayout {
                spacing: 6
                Text { text: "⬆"; font.pixelSize: 14; color: Style.accent }
                Text { text: "Импорт из JSON"; font.pixelSize: Style.fontSizeS
                       font.family: Style.fontFamily; color: Style.accent }
            }
            background: Rectangle {
                radius: Style.radius
                color: parent.hovered ? Style.accentDim : "transparent"
                border.color: parent.hovered ? Style.accent : Style.border
                border.width: 1
                Behavior on color { ColorAnimation { duration: 120 } }
            }
            onClicked: jsonFileDialog.open()
        }
        ToolButton {
            visible: Backend.connected
            contentItem: Text { text: "↻"; font.pixelSize: 18; color: Style.textSec
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter }
            background: Rectangle {
                radius: Style.radius
                color: parent.hovered ? Style.surfaceHigh : "transparent"
            }
            ToolTip.text: "Refresh"
            ToolTip.visible: hovered
            onClicked: Backend.refreshAll()
        }
        Rectangle {
            id: connectBtn

            Layout.preferredWidth: 100
            Layout.preferredHeight: Style.inputH
            radius: Style.radius
            color: Backend.connected ? Style.danger : Style.accent
            Behavior on color { ColorAnimation { duration: 150 } }
            Text {
                anchors.centerIn: parent
                text: Backend.connected ? "Отключиться" : "Подключиться"
                color: "white"
                font.pixelSize: Style.fontSizeS
                font.family: Style.fontFamily
                font.weight: Font.DemiBold
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (Backend.connected)
                        Backend.disconnectDb()
                    else
                        Backend.connectToDb(
                            hostField.text,
                            parseInt(portField.text) || 5432,
                            dbField.text,
                            userField.text,
                            passField.text)
                }
            }
        }
        Rectangle {
            Layout.preferredWidth: 8; Layout.preferredHeight: 8; radius: 4
            color: Backend.connected ? Style.success : Style.textDim
            Behavior on color { ColorAnimation { duration: 300 } }
        }
    }

    component DbField: TextField {
        height: Style.inputH
        font.pixelSize: Style.fontSizeS
        font.family: Style.fontFamily
        color: Style.textPrimary
        placeholderTextColor: Style.textDim
        background: Rectangle {
            radius: Style.radius
            color: Style.bg
            border.color: parent.activeFocus ? Style.accent : Style.border
            border.width: 1
            Behavior on border.color { ColorAnimation { duration: 120 } }
        }
        leftPadding: 8; rightPadding: 8
    }

    FileDialog {
        id: jsonFileDialog
        title: "Выберете json для импорта проектов."
        nameFilters: ["JSON files (*.json)", "All files (*)"]
        onAccepted: Backend.importFromJson(selectedFile.toString())
    }
}
