// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2

Rectangle {
    id: strip
    property real level: 0
    property real peak: 0
    property bool horizontal: false
    readonly property int segments: 10
    color: "#171819"
    radius: 1

    Grid {
        anchors.fill: parent
        anchors.margins: 1
        columns: strip.horizontal ? strip.segments : 1
        spacing: 1
        Repeater {
            model: strip.segments
            Rectangle {
                property int step: strip.horizontal ? index + 1 : strip.segments - index
                width: strip.horizontal ? (strip.width - strip.segments - 1) / strip.segments : strip.width - 2
                height: strip.horizontal ? strip.height - 2 : (strip.height - strip.segments - 1) / strip.segments
                color: strip.level > (step - 1) / strip.segments ? "#82C261" :
                    strip.peak > 0 && Math.ceil(strip.peak * strip.segments) === step ? "#FFBB4A" : "#3E4141"
            }
        }
    }
}
