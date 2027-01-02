// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2

Rectangle {
    id: button
    width: 144
    height: 50
    radius: 5
    property string title
    property string stateText
    property bool engaged: false
    property bool ready: true
    property color accent: "#9FD481"
    signal activated()

    color: hit.pressed ? "#353934" : "#2B2D2E"
    border.width: 1
    border.color: engaged ? accent : "#4D5051"
    opacity: ready ? 1 : 0.72

    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 8
        y: 1
        height: 30
        text: button.title
        color: "#F7F7F7"
        font.family: "Roboto Regular"
        font.pixelSize: 29
        minimumPixelSize: 22
        fontSizeMode: Text.HorizontalFit
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 29
        height: 17
        text: button.stateText
        color: button.engaged ? button.accent : "#C3C6C5"
        font.family: "Roboto Regular"
        font.pixelSize: 14
        font.bold: button.engaged
        verticalAlignment: Text.AlignVCenter
    }

    MouseArea {
        id: hit
        anchors.fill: parent
        enabled: button.ready
        onClicked: button.activated()
    }
}
