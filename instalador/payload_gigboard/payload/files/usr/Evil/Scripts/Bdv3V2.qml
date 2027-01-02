// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2

Item {
    id: panel
    width: 570
    height: 274
    transformOrigin: Item.TopLeft
    scale: (parent && parent.width > 0) ? (parent.width / 570.0) : 1.0
    property var blockPage
    property int navIndex: -1
    property int selected: -1
    property int editing: -1
    // TREBLE e BASS: o valor do Evil e em Hz (linear) e a tela e em dB (curva). O seletor gira pela curva da tela:
    // o clique entra no modo virtual, o giro chega como navegacao (pe_item) e vira 1% por passo; outro clique sai.
    property int virt: -1
    function curved(index) { return (index === 2 || index === 5) && typeof blockPage.parameterClicked === "function"; }   // a Pedalboard (3 knobs) nao tem essa navegacao
    function enterCurve(index) {
        virt = -1;
        blockPage.cppPage.editParameter(-1);
        blockPage.parameterClicked(index, 0, true);
        selected = editing = virt = index;
    }
    function turnCurve(index) {
        if (index === virt)
            return virt;
        var home = virt + blockPage.modParamNavigationMin;
        var steps = index >= 0 ? index - virt : blockPage.navIndex > home ? 1 : -1;
        var p = redirected(nativeSlots[virt]);
        if (p) {
            var n = virt === 5 ? 480 : 19500, now = Math.round(p.value * n);   // o Evil guarda Hz inteiros
            var to = Math.round(n * nativeValue(virt, Math.max(0, Math.min(1, Math.round(position(virt, p.value) * 100 + steps) / 100))));
            if (to === now)
                to += steps > 0 ? 1 : -1;
            p.value = Math.max(0, Math.min(1, (to + 0.25) / n));
        }
        if (index < 0)
            blockPage.cppPage.updateNavigationIndex(home);
        return virt;
    }
    readonly property var nativeSlots: [4, 2, 7, 5, 3, 6, 8, 0, 10]
    readonly property var voicingNames: ["V2 500 Hz", "V2 1 kHz", "RAW 500 Hz",
                                        "RAW 1 kHz", "V1 Late", "V1 Early"]
    property string moduleName: blockPage && blockPage.moduleTypeProp &&
        blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : ""
    property var mode: /^Pitch Delay( 2)?$/.test(moduleName)
                       ? control("/Engine/Patch/" + moduleName + "/Mode") : null
    property var tails: redirected(10)
    property int profile: mode ? mode.index : -1
    readonly property int voicing: profile < 0 ? -1 :
                                    profile <= 5 ? profile : profile === 13 ? 0 : profile % 6
    readonly property bool highMid: voicing === 1 || voicing === 3
    readonly property bool midShiftAvailable: voicing >= 0 && voicing < 4
    property bool deepBass: tails ? tails.state : false
    property color accent: "#ffd352"

    function control(path) {
        var entry = Evil.getProperty(path);
        return entry && entry.translator ? entry.translator : null;
    }

    function redirected(index) {
        return moduleName ? control("/Engine/RedirCtrl/ParamRedirected" + index) : null;
    }

    function level(v) {
        return v <= 10 / 11 ? 26.4 * v - 24 : 132 * (v - 10 / 11);
    }

    function position(index, raw) {
        if (index === 5)
            return Math.log((20 + 480 * raw) / 20) / Math.log(25);
        if (index === 2)
            return Math.log((500 + 19500 * raw) / 500) / Math.log(40);
        return raw;
    }

    function nativeValue(index, position) {
        if (index === 5)
            return (Math.pow(25, position) - 1) / 24;
        if (index === 2)
            return (Math.pow(40, position) - 1) / 39;
        return position;
    }

    function format(index, value) {
        if (index === 0)
            return formatDb(level(value));
        if (index === 2 || index === 5 || index === 6) {
            var db = (value - 0.5) * 24;
            return formatDb(db);
        }
        return Math.round(100 * value) + "%";
    }

    function formatDb(value) {
        var db = Math.abs(value) < 0.05 ? 0 : value;
        return (db > 0 ? "+" : "") + db.toFixed(1) + " dB";
    }

    function attach() {
        if (!blockPage)
            return;
        blockPage.subPageLoaded(0);
        blockPage.parametersAreLoaded({
            items: function () { return panel.nativeSlots.length + panel.voicingNames.length; },
            pe_item: function (index) {
                if (panel.virt >= 0)
                    return panel.turnCurve(index);
                panel.selected = index;
                if (index === -1)
                    panel.editing = -1;
                return index;
            },
            pe_press: function (index) { return panel.activate(index); }
        });
    }

    function selectKnob(index) {
        if (curved(index)) {
            enterCurve(index);
            return;
        }
        virt = -1;
        selected = editing = index;
        blockPage.parameterClicked(index, nativeSlots[index], false);
    }

    function selectVoicing(target) {
        // Preserve the original native alias when the current voicing is selected again.
        if (mode && target !== voicing)
            mode.index = target;
    }

    function activate(index) {
        if (!blockPage || index < 0 || index >= nativeSlots.length + voicingNames.length)
            return -1;
        selected = index;
        virt = -1;
        if (index >= 7) {
            editing = -1;
            blockPage.parameterClicked(index, 0, true);
            if (index === 7 && midShiftAvailable)
                selectVoicing(voicing ^ 1);
            if (index === 8 && tails)
                tails.state = !deepBass;
            if (index >= nativeSlots.length)
                selectVoicing(index - nativeSlots.length);
        } else if (editing === index) {
            editing = -1;
        } else {
            selectKnob(index);
        }
        if (editing === -1)
            blockPage.cppPage.editParameter(-1);
        return editing;
    }

    onBlockPageChanged: attach()
    onModuleNameChanged: {
        selected = -1;
        editing = -1;
        virt = -1;
    }

    Rectangle {
        x: 0
        y: 9
        width: 570
        height: 202
        radius: 7
        color: "#141518"
        border.color: "#34363a"

        Repeater {
            model: panel.nativeSlots.length

            Rectangle {
                id: tile
                property int slot: index
                property bool isSwitch: slot >= 7
                property var parameter: slot === 7 ? panel.mode : panel.redirected(panel.nativeSlots[slot])
                property real value: parameter && !isSwitch ? panel.position(slot, parameter.value) : 0
                property bool chosen: panel.selected === slot
                x: slot < 5 ? 8 + 111 * slot : 8 + 139 * (slot - 5)
                y: slot < 5 ? 8 : 105
                width: slot < 5 ? 108 : 135
                height: 89
                radius: 5
                color: chosen ? "#2c291f" : "#202124"
                border.color: panel.editing === slot ? "#fff0c9" : chosen ? panel.accent : "#3e4044"
                border.width: chosen ? 2 : 1

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 12
                    text: ["LEVEL", "BLEND", "TREBLE", "PRESENCE", "DRIVE",
                           "BASS", "MID", "MID SHIFT", "BASS SHIFT"][tile.slot]
                    color: "#eee9dc"
                    font.pixelSize: 15
                    font.bold: true
                }

                Text {
                    visible: !tile.isSwitch
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 34
                    text: panel.format(tile.slot, tile.value)
                    color: panel.accent
                    font.pixelSize: 24
                }

                Rectangle {
                    visible: !tile.isSwitch
                    x: 10
                    y: 73
                    width: parent.width - 20
                    height: 5
                    radius: 2
                    color: "#44464a"
                    Rectangle {
                        width: parent.width * Math.max(0, Math.min(1, tile.value))
                        height: parent.height
                        radius: 2
                        color: panel.accent
                    }
                }

                Repeater {
                    model: tile.isSwitch ? 2 : 0
                    Rectangle {
                        x: 7 + 62 * index
                        y: 37
                        width: 59
                        height: 41
                        radius: 4
                        property bool active: tile.slot === 7
                            ? panel.voicing >= 0 && panel.highMid === (index === 1)
                            : panel.deepBass === (index === 0)
                        opacity: tile.slot === 7 && !panel.midShiftAvailable && index === 1 ? 0.38 : 1
                        color: active ? panel.accent : "#303237"
                        Text {
                            anchors.centerIn: parent
                            text: tile.slot === 7
                                  ? index === 0 && panel.voicing >= 4 ? "500 Hz\nFIXED" :
                                    ["500 Hz", "1 kHz"][index]
                                  : ["40 Hz", "80 Hz"][index]
                            color: parent.active ? "#151515" : "#e6e4de"
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: tile.slot === 7 && index === 0 && panel.voicing >= 4 ? 12 : 15
                            font.bold: parent.active
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !!panel.blockPage && !!tile.parameter &&
                        (tile.slot !== 7 || panel.midShiftAvailable) &&
                        (tile.isSwitch || tile.parameter.editable)
                    property real startX: 0
                    property real startValue: 0
                    property bool dragged: false
                    onPressed: {
                        startX = mouse.x;
                        startValue = tile.value;
                        dragged = false;
                    }
                    onPositionChanged: {
                        if (!pressed || tile.isSwitch)
                            return;
                        if (!dragged && Math.abs(mouse.x - startX) > 4) {
                            dragged = true;
                            panel.selectKnob(tile.slot);
                        }
                        if (dragged) {
                            var target = Math.max(0, Math.min(1,
                                startValue + (mouse.x - startX) / (width - 12)));
                            tile.parameter.value = panel.nativeValue(tile.slot, target);
                        }
                    }
                    onClicked: {
                        if (!dragged && (!tile.isSwitch ||
                            (tile.slot === 7 && panel.highMid !== (mouse.x >= width / 2)) ||
                            (tile.slot === 8 && panel.deepBass !== (mouse.x < width / 2))))
                            panel.activate(tile.slot);
                    }
                }
            }
        }
    }

    Text {
        x: 5
        y: 218
        text: "VOICING"
        color: "#eee9dc"
        font.pixelSize: 12
        font.bold: true
    }

    Row {
        objectName: "voicingRow"
        x: 3
        y: 234
        spacing: 6

        Repeater {
            model: panel.voicingNames

            Rectangle {
                property int navigationSlot: panel.nativeSlots.length + index
                property bool current: panel.voicing === index
                property bool chosen: panel.selected === navigationSlot
                width: 89
                height: 40
                radius: 5
                color: current ? panel.accent : "#303237"
                border.color: chosen ? "#fff0c9" : current ? panel.accent : "#3e4044"
                border.width: chosen ? 2 : 1

                Text {
                    anchors.centerIn: parent
                    text: modelData
                    color: parent.current ? "#151515" : "#e6e4de"
                    font.pixelSize: 13
                    font.bold: true
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !!panel.mode
                    onClicked: panel.activate(parent.navigationSlot)
                }
            }
        }
    }
}
