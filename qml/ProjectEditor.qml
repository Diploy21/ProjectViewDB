import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: Style.surface


    property int    projectId:   -1
    property string designation: ""
    property string startDate:   ""
    property string endDate:     ""
    property string comment:     ""
    property int    parentId:    -1
    property int    depth:        0

    function loadProject(id, des, sd, ed, cmt, pid, dep) {
        projectId   = id
        designation = des
        startDate   = sd
        endDate     = ed
        comment     = cmt
        parentId    = pid
        depth       = dep

        startPicker.text  = sd.substring(0, 10)
        endPicker.text    = ed.substring(0, 10)
        commentEdit.text  = cmt


        const flat = Backend.getAllProjectsFlat()
        parentModel.clear()
        let currentIdx = 0
        for (let i = 0; i < flat.length; i++) {
            if (flat[i].id === id) continue
            parentModel.append({ pid: flat[i].id, label: flat[i].designation })
            if (flat[i].id === pid) currentIdx = parentModel.count - 1
        }
        parentCombo.currentIndex = currentIdx
        errorText.text = ""
    }


    Column {
        anchors.centerIn: parent
        visible: root.projectId === -1
        spacing: 10
        Text { anchors.horizontalCenter: parent.horizontalCenter
               text: "←"; font.pixelSize: 32; color: Style.textDim }
        Text { text: "Выберете проект"
               color: Style.textDim; font.pixelSize: Style.fontSizeM
               font.family: Style.fontFamily }
    }


    ColumnLayout {
        anchors { fill: parent; margins: Style.paddingLg }
        visible: root.projectId !== -1
        spacing: 0


        Rectangle {
            Layout.fillWidth: true
            height: Style.headerH
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                spacing: 8


                Rectangle {
                    width: 24; height: 24; radius: 4
                    color: Style.depthColors[Math.min(root.depth, 4)]
                    opacity: 0.9
                    Text {
                        anchors.centerIn: parent
                        text: root.depth
                        color: "white"
                        font.pixelSize: 11
                        font.weight: Font.Bold
                    }
                }

                Text {
                    text: root.designation
                    color: Style.textPrimary
                    font.pixelSize: Style.fontSizeL
                    font.family: Style.fontFamily
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }


                Rectangle {
                    width: 30; height: 30; radius: Style.radius
                    color: deleteHover.containsMouse ? "#3d1515" : "transparent"
                    border.color: deleteHover.containsMouse ? Style.danger : Style.border
                    border.width: 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Text { anchors.centerIn: parent; text: "🗑"; font.pixelSize: 14 }

                    MouseArea {
                        id: deleteHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: deleteDialog.open()
                    }
                    ToolTip.text: "Удалить проект(вместе с дочерними)"
                    ToolTip.visible: deleteHover.containsMouse
                }
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Style.border }
        Item { height: Style.padding }


        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            InfoChip { label: "ID";    value: "#" + root.projectId }
            InfoChip { label: "Глубина"; value: root.depth + " / 5" }
        }

        Item { height: Style.paddingLg }


        SectionLabel { text: "Диапазон" }
        Item { height: 8 }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 10

            FieldLabel { text: "Начало" }
            FieldLabel { text: "Конец" }

            DateField {
                id: startPicker
                Layout.fillWidth: true
                placeholderText: "YYYY-MM-DD"
            }

            DateField {
                id: endPicker
                Layout.fillWidth: true
                placeholderText: "YYYY-MM-DD"
            }
        }

        Item { height: Style.padding }


        Rectangle {
            Layout.fillWidth: true
            height: 42
            radius: Style.radius
            color: Style.bg
            border.color: Style.border; border.width: 1

            RowLayout {
                anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                spacing: 8

                Text { text: "Смещение"; color: Style.textSec
                       font.pixelSize: Style.fontSizeS; font.family: Style.fontFamily }

                TextField {
                    id: shiftDays
                    Layout.preferredWidth: 60
                    height: 28
                    text: "0"
                    placeholderText: "дни"
                    color: Style.textPrimary
                    font.pixelSize: Style.fontSizeS
                    font.family: Style.fontFamily
                    horizontalAlignment: Text.AlignHCenter
                    validator: IntValidator { bottom: -3650; top: 3650 }
                    background: Rectangle { radius: 4; color: Style.surfaceHigh; border.color: Style.border; border.width:1 }
                }

                Text { text: "дней"; color: Style.textSec
                       font.pixelSize: Style.fontSizeS; font.family: Style.fontFamily }

                Item { Layout.fillWidth: true }

                SmallButton {
                    label: "Сдвинуть"
                    onClicked: {
                        const d = parseInt(shiftDays.text) || 0
                        if (d === 0) return
                        const sd = new Date(startPicker.text)
                        const ed = new Date(endPicker.text)
                        if (isNaN(sd) || isNaN(ed)) return
                        sd.setDate(sd.getDate() + d)
                        ed.setDate(ed.getDate() + d)
                        startPicker.text = sd.toISOString().substring(0,10)
                        endPicker.text   = ed.toISOString().substring(0,10)
                    }
                }
            }
        }

        Item { height: Style.paddingLg }


        SectionLabel { text: "Родительский проект" }
        Item { height: 8 }

        ComboBox {
            id: parentCombo

            Layout.fillWidth: true
            height: Style.inputH
            model: ListModel { id: parentModel }
            textRole: "label"
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            contentItem: Text {
                leftPadding: 8
                text: parentCombo.displayText
                color: Style.textPrimary
                font: parentCombo.font
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            background: Rectangle {
                radius: Style.radius
                color: Style.bg
                border.color: parentCombo.activeFocus ? Style.accent : Style.border
                border.width: 1
                Behavior on border.color { ColorAnimation { duration: 120 } }
            }
            delegate: ItemDelegate {
                width: parentCombo.width
                height: Style.itemHeight
                contentItem: Text {
                    text: model.label
                    color: Style.textPrimary
                    font.pixelSize: Style.fontSizeS
                    font.family: Style.fontFamily
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                background: Rectangle {
                    color: highlighted ? Style.accentDim : Style.surfaceHigh
                }
            }

            popup: Popup {
                y: parentCombo.height + 2
                width: parentCombo.width
                implicitHeight: Math.min(contentItem.implicitHeight, 240)
                padding: 1
                contentItem: ListView {
                    clip: true
                    implicitHeight: contentHeight
                    model: parentCombo.delegateModel
                    currentIndex: parentCombo.highlightedIndex
                    ScrollIndicator.vertical: ScrollIndicator {}
                }
                background: Rectangle {
                    radius: Style.radius
                    color: Style.surfaceHigh
                    border.color: Style.border; border.width: 1
                }
            }
        }

        Item { height: Style.paddingLg }


        SectionLabel { text: "Комментарий" }
        Item { height: 8 }

        Rectangle {
            Layout.fillWidth: true
            height: 70
            radius: Style.radius
            color: Style.bg
            border.color: Style.border; border.width: 1

            TextArea {
                id: commentEdit
                anchors { fill: parent; margins: 6 }
                color: Style.textSec
                font.pixelSize: Style.fontSizeS
                font.family: Style.fontFamily
                wrapMode: Text.Wrap
                readOnly: true
                background: Item {}
            }
        }

        Item { height: Style.padding }


        Text {
            id: errorText
            Layout.fillWidth: true
            color: Style.danger
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
            wrapMode: Text.Wrap
            visible: text.length > 0
        }

        Item { Layout.fillHeight: true }


        Rectangle {
            Layout.fillWidth: true
            height: 42
            radius: Style.radius
            color: saveHover.containsMouse ? Style.accentHover : Style.accent
            Behavior on color { ColorAnimation { duration: 120 } }

            Text {
                anchors.centerIn: parent
                text: "Сохранить"
                color: "white"
                font.pixelSize: Style.fontSizeM
                font.family: Style.fontFamily
                font.weight: Font.DemiBold
            }

            MouseArea {
                id: saveHover
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.saveChanges()
            }
        }

        Item { height: Style.padding }
    }


    function saveChanges() {
        errorText.text = ""

        const sd = startPicker.text.trim()
        const ed = endPicker.text.trim()


        if (!/^\d{4}-\d{2}-\d{2}$/.test(sd) || !/^\d{4}-\d{2}-\d{2}$/.test(ed)) {
            errorText.text = "Dates must be in YYYY-MM-DD format"
            return
        }
        if (new Date(sd) >= new Date(ed)) {
            errorText.text = "Дата начала должна быть меньше даты окончания"
            return
        }


        Backend.updateDates(root.projectId, sd + "T00:00:00", ed + "T23:59:59")


        const selectedPid = parentModel.get(parentCombo.currentIndex)?.pid ?? -1
        if (selectedPid !== root.parentId)
            Backend.updateParent(root.projectId, selectedPid)
    }


    component InfoChip: Rectangle {
        property string label: ""
        property string value: ""
        height: 26; radius: 4
        color: Style.bg
        border.color: Style.border; border.width: 1
        implicitWidth: chipRow.implicitWidth + 16

        RowLayout {
            id: chipRow
            anchors.centerIn: parent
            spacing: 6
            Text { text: label; color: Style.textDim
                   font.pixelSize: 10; font.family: Style.fontFamily
                   font.capitalization: Font.AllUppercase; font.letterSpacing: 0.8 }
            Text { text: value; color: Style.textPrimary
                   font.pixelSize: Style.fontSizeS; font.family: Style.fontFamily
                   font.weight: Font.DemiBold }
        }
    }

    component SectionLabel: Text {
        color: Style.textDim
        font.pixelSize: 10
        font.family: Style.fontFamily
        font.letterSpacing: 1.5
        font.capitalization: Font.AllUppercase
    }

    component FieldLabel: Text {
        color: Style.textSec
        font.pixelSize: Style.fontSizeS
        font.family: Style.fontFamily
    }

    component DateField: TextField {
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
        leftPadding: 8
    }

    component SmallButton: Rectangle {
        property string label: ""
        signal clicked()

        height: 28; radius: Style.radius
        implicitWidth: lbl.implicitWidth + 20
        color: smHover.containsMouse ? Style.accentDim : Style.surfaceHigh
        border.color: smHover.containsMouse ? Style.accent : Style.border
        border.width: 1
        Behavior on color { ColorAnimation { duration: 100 } }

        Text {
            id: lbl
            anchors.centerIn: parent
            text: parent.label
            color: Style.accent
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
        }
        MouseArea {
            id: smHover
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: parent.clicked()
        }
    }


    Dialog {
        id: deleteDialog
        title: "Delete project?"
        modal: true
        anchors.centerIn: Overlay.overlay

        background: Rectangle {
            radius: Style.radiusLg
            color: Style.surface
            border.color: Style.border; border.width: 1
        }

        header: Rectangle {
            height: 50; color: "transparent"
            Text {
                anchors { left: parent.left; leftMargin: Style.paddingLg; verticalCenter: parent.verticalCenter }
                text: "Удалить проект?"
                color: Style.textPrimary
                font.pixelSize: Style.fontSizeL
                font.family: Style.fontFamily
                font.weight: Font.DemiBold
            }
        }

        contentItem: Column {
            spacing: 8
            padding: Style.paddingLg
            Text {
                text: "Удалить <b>" + root.designation + "</b> и все подпроекты?"
                color: Style.textSec
                font.pixelSize: Style.fontSizeM
                font.family: Style.fontFamily
                textFormat: Text.RichText
            }
            Text {
                text: "Это действие не может быть отменено."
                color: Style.danger
                font.pixelSize: Style.fontSizeS
                font.family: Style.fontFamily
            }
        }

        footer: RowLayout {
            spacing: 10
            Item { Layout.fillWidth: true }
            DialogButton { text: "Отмена"; onClicked: deleteDialog.close() }
            DialogButton {
                text: "Удалить"
                accent: true
                dangerMode: true
                onClicked: {
                    deleteDialog.close()
                    Backend.deleteProject(root.projectId)
                    root.projectId = -1
                }
            }
            Item { width: Style.padding }
        }
    }

    component DialogButton: Rectangle {
        property string text: ""
        property bool accent: false
        property bool dangerMode: false
        signal clicked()

        height: 34; radius: Style.radius
        implicitWidth: dbLabel.implicitWidth + 24
        color: {
            if (dangerMode) return dbHover.containsMouse ? Style.danger : "#3d1515"
            if (accent)     return dbHover.containsMouse ? Style.accentHover : Style.accent
            return dbHover.containsMouse ? Style.surfaceHigh : Style.bg
        }
        border.color: dangerMode ? Style.danger : (accent ? "transparent" : Style.border)
        border.width: 1
        Behavior on color { ColorAnimation { duration: 100 } }

        Text {
            id: dbLabel
            anchors.centerIn: parent
            text: parent.text
            color: parent.accent || parent.dangerMode ? "white" : Style.textSec
            font.pixelSize: Style.fontSizeS
            font.family: Style.fontFamily
        }
        MouseArea {
            id: dbHover
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: parent.clicked()
        }
    }


    Connections {
        target: Backend
        function onErrorOccurred(operation, message) {
            if (root.projectId !== -1)
                errorText.text = "[" + operation + "] " + message
        }
    }
}
