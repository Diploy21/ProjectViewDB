pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ProjectDB 1.0

Rectangle {
    id: root

    signal projectSelected(int projectId, string designation,
                           string startDate,  string endDate,
                           string comment,    int parentId, int depth)

    color: Style.surface


    Connections {
        target: TreeModel
        function onModelReset()   { countLabel.text = tree.rows + " items" }
        function onRowsInserted() { countLabel.text = tree.rows + " items" }
        function onRowsRemoved()  { countLabel.text = tree.rows + " items" }
    }
    Rectangle {
        id: header
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: Style.headerH
        color: Style.surfaceHigh

        RowLayout {
            anchors { fill: parent; leftMargin: Style.padding; rightMargin: Style.padding }
            Text {
                text: "Проекты"
                color: Style.textPrimary
                font.pixelSize: Style.fontSizeM
                font.family: Style.fontFamily
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Text {
                id: countLabel
                color: Style.textDim
                font.pixelSize: Style.fontSizeS
                font.family: Style.fontFamily
            }
        }
    }
    Rectangle {
        id: searchBar
        anchors { top: header.bottom; left: parent.left; right: parent.right
                  topMargin: Style.padding; leftMargin: Style.padding; rightMargin: Style.padding }
        height: Style.inputH
        radius: Style.radius
        color: Style.bg
        border.color: searchField.activeFocus ? Style.accent : Style.border
        border.width: 1
        Behavior on border.color { ColorAnimation { duration: 120 } }

        RowLayout {
            anchors { fill: parent; leftMargin: 8; rightMargin: 8 }
            Text { text: "⌕"; color: Style.textDim; font.pixelSize: 15 }
            TextField {
                id: searchField
                Layout.fillWidth: true
                placeholderText: "Поиск..."
                placeholderTextColor: Style.textDim
                color: Style.textPrimary
                font.pixelSize: Style.fontSizeS
                font.family: Style.fontFamily
                background: Item {}
            }
        }
    }
    TreeView {
        id: tree
        property int selectedId: -1

        anchors {
            top: searchBar.bottom
            topMargin: 8
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        model: TreeModel
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: TreeViewDelegate {
            id: delegateRoot

            readonly property int     projectId:   treeView.model.data(treeView.index(row, 0), Qt.UserRole + 1)
            readonly property string  designation: treeView.model.data(treeView.index(row, 0), Qt.UserRole + 2)
            readonly property string  startDate:   treeView.model.data(treeView.index(row, 0), Qt.UserRole + 3)
            readonly property string  endDate:     treeView.model.data(treeView.index(row, 0), Qt.UserRole + 4)
            readonly property string  comment:     treeView.model.data(treeView.index(row, 0), Qt.UserRole + 5)
            readonly property int     parentId:    treeView.model.data(treeView.index(row, 0), Qt.UserRole + 6)
            readonly property int     modelDepth:  treeView.model.data(treeView.index(row, 0), Qt.UserRole + 7)
            readonly property bool    hasKids:     treeView.model.data(treeView.index(row, 0), Qt.UserRole + 8)

            implicitWidth:  tree.width
            implicitHeight: visible ? Style.itemHeight : 0
            visible: searchField.text.length === 0 || designation.toLowerCase().includes(searchField.text.toLowerCase())
            indicator: Item {
                width: 20;
                height: parent.height;
                Text {
                    anchors.centerIn: parent
                    text: delegateRoot.hasKids ? (delegateRoot.expanded ? "▾" : "▸") : "·"
                    color: delegateRoot.hasKids ? Style.accent : Style.textDim
                    font.pixelSize: delegateRoot.hasKids ? 13 : 10
                }
            }
            background: Rectangle {
                anchors.fill: parent
                color: {
                    if (delegateRoot.projectId === tree.selectedId) return Style.accentDim
                    if (rowMouse.containsMouse) return Style.surfaceHigh
                    return "transparent"
                }
                Behavior on color { ColorAnimation { duration: 80 } }
            }
            Rectangle {
                width: parent.width; height: 3; radius: 1.5
                anchors.bottom: parent.bottom
                color: Style.depthColors[Math.min(delegateRoot.modelDepth, 4)]
                opacity: 0.85
            }
            RowLayout {
                anchors {
                    left: parent.left;
                    leftMargin: 20 + delegateRoot.modelDepth * 16
                    right: parent.right;
                    rightMargin: 8
                    verticalCenter: parent.verticalCenter
                }
                spacing: 6

                Column {
                    spacing: 1
                    Layout.fillWidth: true

                    Text {
                        text: delegateRoot.designation
                        color: Style.textPrimary
                        font.pixelSize: Style.fontSizeS
                        font.family: Style.fontFamily
                        font.weight: delegateRoot.modelDepth === 0 ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                        width: parent.width
                    }
                    Text {
                        text: delegateRoot.startDate.substring(0,10)
                              + " → " + delegateRoot.endDate.substring(0,10)
                        color: Style.textDim
                        font.pixelSize: 10
                        font.family: Style.fontFamily
                    }
                }
            }
            MouseArea {
                id: rowMouse
                anchors.fill: parent
                hoverEnabled: true
                propagateComposedEvents: true
                onClicked: {
                    tree.selectedId = delegateRoot.projectId
                    root.projectSelected(
                        delegateRoot.projectId,
                        delegateRoot.designation,
                        delegateRoot.startDate,
                        delegateRoot.endDate,
                        delegateRoot.comment,
                        delegateRoot.parentId,
                        delegateRoot.modelDepth)
                }
            }
        }
        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            contentItem: Rectangle { implicitWidth: 4; radius: 2; color: Style.border }
        }
        ScrollBar.horizontal: ScrollBar {
            policy: ScrollBar.AsNeeded
            contentItem: Rectangle { implicitWidth: 4; radius: 2; color: Style.border }
        }

        Connections {
            target: TreeModel
            function onModelReset() {
                Qt.callLater(function() {
                    for (let r = 0; r < tree.rows; ++r)
                        tree.expand(tree.index(r, 0))
                })
            }
        }
    }
    Column {
        anchors.centerIn: parent
        visible: tree.rows === 0 && Backend.connected
        spacing: 8
        Text { anchors.horizontalCenter: parent.horizontalCenter
               text: "📂"; font.pixelSize: 36 }
        Text { text: "Пока нет проектов"; color: Style.textDim
               font.pixelSize: Style.fontSizeM; font.family: Style.fontFamily }
        Text { text: "Импортируйте файл JSON, чтобы начать работу"; color: Style.textDim
               font.pixelSize: Style.fontSizeS; font.family: Style.fontFamily }
    }
    Column {
        anchors.centerIn: parent
        visible: !Backend.connected
        spacing: 8
        Text { anchors.horizontalCenter: parent.horizontalCenter
               text: "🔌"; font.pixelSize: 36 }
        Text { text: "Нет соединения"; color: Style.textDim
               font.pixelSize: Style.fontSizeM; font.family: Style.fontFamily }
    }
}
