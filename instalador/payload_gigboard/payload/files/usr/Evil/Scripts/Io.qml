// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2
import "VnIoMeterSettings.js" as Setting

VnFooterButton {
    id: toggle
    width: 152
    property bool checked: Setting.read(Evil)
    title: "I/O METER"
    stateText: checked ? "ON" : "OFF"
    engaged: checked
    onActivated: checked = Setting.write(Evil, !checked)
}
