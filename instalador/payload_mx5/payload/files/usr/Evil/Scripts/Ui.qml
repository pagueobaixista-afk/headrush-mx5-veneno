// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2
import "VnRigStatusSettings.js" as Setting

Row {
    id: controls
    spacing: 8
    property bool includeRigHold: true
    property int buttonWidth: 144

    VnFooterButton {
        id: statusButton
        width: controls.buttonWidth
        property string mode: Setting.read(Evil)
        title: "EXP / BPM"
        stateText: mode.toUpperCase()
        engaged: mode !== "off"
        accent: mode === "tap" ? "#FFBF24" : "#9FD481"
        onActivated: mode = Setting.advance(Evil)
    }

    OnPress {
        height: 50
        width: controls.includeRigHold ? 2 * buttonWidth + controls.spacing : buttonWidth
        buttonWidth: controls.buttonWidth
        showRigHold: controls.includeRigHold
    }
}
