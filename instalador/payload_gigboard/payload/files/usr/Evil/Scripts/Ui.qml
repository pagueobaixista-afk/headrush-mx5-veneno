// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2
import "VnRigStatusSettings.js" as Setting
// Gigboard: EXP/BPM do rig (ON PRESS e RIG HOLD sao so da MX5)
Row {
    id: controls
    spacing: 8
    transformOrigin: Item.TopLeft
    scale: 1.6
    VnFooterButton {
        width: 152
        property string mode: Setting.read(Evil)
        title: "EXP / BPM"
        stateText: mode.toUpperCase()
        engaged: mode !== "off"
        accent: mode === "tap" ? "#FFBF24" : "#9FD481"
        onActivated: mode = Setting.advance(Evil)
    }
}
