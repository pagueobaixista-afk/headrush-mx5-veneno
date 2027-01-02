// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// v9.4: aba STARCZ no Model Selector (acima de Amp). Toque abre/fecha a lista dos pedais do mod;
// cada item usa o atalho do ListSelectorPanel (p.namGo: procura o bloco nativo nas categorias e abre a lista dele).
// v9.6: a aba passa a se chamar BASS; o NAM A2 PRO sai dela e vira um atalho proprio, acima da aba (toque direto).
// v10: atalho IR STARCZ entre o NAM A2 PRO e o BASS (tirado na v10b: abria Reverb).
// v11.7: letras e margens acompanham a altura do botao (Pedalboard/Gig usam 90 px).
// aba BASS vira STARCZ e lista todos os pedais modificados (padrao Starcz).
// v10b: a categoria nativa Custom IR sobe para logo abaixo do BASS (a linha original dela e escondida no ListSelectorPanel).
import QtQuick 2.2

Column {
    id: aba
    property var p: null        // ListSelectorPanel (itemPanel)
    property real bh: 54        // altura do botao da lista
    property real sp: 3         // espaco entre botoes
    readonly property real k: bh / 54   // escala das letras: 1 na MX5 (54 px), ~1,67 na Pedalboard/Gig (90 px)
    property bool aberta: false
    readonly property string sel: !p ? "" : p.at ? p.vw.namItem : p.cv(p.currentIndex) ? ci : ""   // atalho aberto: fica destacado
    spacing: sp
    // altura explicita: o Loader do ListSelectorPanel usa item.height para empurrar o botao Amp
    height: 4 * bh + 3 * sp + (aberta ? pedais.length * (bh + sp) : 0)
    readonly property var todas: ["Distortion", "Modulation", "Expression", "Dynamics/EQ", "Reverb/Delay", "Pitch"]
    readonly property var nam: ["NAM A2 PRO", "8-Bit Crush", ["Distortion"]]
    readonly property var lite: ["NAM LITE", "Ring Mod", ["Modulation"]]
    readonly property string ci: "Custom IR"   // nome nativo da categoria
    readonly property var pedais: [
        ["DROP STARCZ", "Panner", ["Modulation", "Expression", "Dynamics/EQ"]],
        ["SYNTH STARCZ", "Smart Harm", ["Modulation"]],
        ["BD DI V3", "Pitch Delay", todas],
        ["DARK 7000", "B Dist 7000", ["Distortion"]],
        ["STARCZ VINTAGE", "Detune", ["Modulation"]],
        ["AO900", "AO900 01 R2", ["Amp"]],   // a categoria Amp lista presets: o atalho carrega o primeiro do AO900
        ["CORE DRIVE", "Ten Freq EQ", ["Dynamics/EQ"].concat(todas)],
        ["HEAVY DIST", "AIR Filter", ["Modulation"].concat(todas)],
        ["CHORUS PRO", "Shimmer", ["Reverb/Delay"].concat(todas)],
        ["SUB OCTAVER", "Multi Chorus", ["Modulation"].concat(todas)],
        ["ANALOG MOD", "Reso Delay", ["Reverb/Delay"].concat(todas)],
        ["FUNK FILTER", "Dyn Delay", ["Reverb/Delay"].concat(todas)],
        ["BASS BIG MUFFIN", "Tri Fuzz", ["Distortion"]],
        ["TYNDER", "Anxiety OD", ["Distortion"]],
        ["TS STARCZ", "Green JRC-OD", ["Distortion"]],
        ["BOO BOOSTER", "White Boost", ["Distortion"]],
        ["STARCZ CALQ", "Graphic EQ", ["Dynamics/EQ"]],
        ["STARCZ COMP", "Side Comp", ["Dynamics/EQ"]],
        ["STARCZ PARAEQ", "Para EQ", ["Dynamics/EQ"]],
        ["STARCZ SIMPLE EQ", "Bass EQ", ["Dynamics/EQ"]],
        ["STARCZ DELAY", "AIR Delay", ["Reverb/Delay"]],
        ["STARCZ VERB", "Party Verb", ["Reverb/Delay"]]
    ]

    function botao(item, aperto) { return aperto ? "#44F511" : item ? "#2c2d30" : "#3b3b3d"; }

    // atalho proprio do NAM A2 PRO (fora da aba)
    MouseArea {
        id: atNam
        width: aba.width; height: aba.bh
        readonly property bool on: pressed || aba.sel === aba.nam[1]
        onClicked: if (aba.p) aba.p.namGo(aba.nam[1], aba.nam[2])
        Rectangle { anchors.fill: parent; color: aba.botao(false, atNam.on) }
        Rectangle { width: 6 * aba.k; height: parent.height; color: "#ff6a55"; visible: !atNam.on }
        Text {
            x: 20 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: aba.nam[0]; color: atNam.on ? "black" : "white"
            font.pixelSize: 28 * aba.k; font.letterSpacing: 1.8
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 14 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: ">"; color: atNam.on ? "black" : "white"; font.pixelSize: 26 * aba.k; font.bold: true
        }
    }

    // v16: atalho proprio do NAM LITE (Ring Mod), mesma cara do NAM A2 PRO, beirada na cor da tela dele
    MouseArea {
        id: atLite
        width: aba.width; height: aba.bh
        readonly property bool on: pressed || aba.sel === aba.lite[1]
        onClicked: if (aba.p) aba.p.namGo(aba.lite[1], aba.lite[2])
        Rectangle { anchors.fill: parent; color: aba.botao(false, atLite.on) }
        Rectangle { width: 6 * aba.k; height: parent.height; color: "#3fd0c9"; visible: !atLite.on }
        Text {
            x: 20 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: aba.lite[0]; color: atLite.on ? "black" : "white"
            font.pixelSize: 28 * aba.k; font.letterSpacing: 1.8
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 14 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: ">"; color: atLite.on ? "black" : "white"; font.pixelSize: 26 * aba.k; font.bold: true
        }
    }

    MouseArea {
        id: cab
        width: aba.width; height: aba.bh
        onClicked: aba.aberta = !aba.aberta
        Rectangle { anchors.fill: parent; color: aba.botao(false, cab.pressed) }
        Rectangle { width: 6 * aba.k; height: parent.height; color: "#44F511"; visible: !cab.pressed }
        Text {
            x: 20 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: "STARCZ"; color: cab.pressed ? "black" : "white"
            font.pixelSize: 28 * aba.k; font.letterSpacing: 1.8
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 14 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: aba.aberta ? "-" : "+"; color: cab.pressed ? "black" : "white"; font.pixelSize: 30 * aba.k; font.bold: true
        }
    }

    Repeater {
        model: aba.aberta ? aba.pedais.length : 0
        MouseArea {
            id: it
            width: aba.width; height: aba.bh
            readonly property bool on: pressed || aba.sel === aba.pedais[index][1]
            onClicked: if (aba.p) aba.p.namGo(aba.pedais[index][1], aba.pedais[index][2])
            Rectangle { anchors.fill: parent; color: aba.botao(true, it.on) }
            Text {
                x: 44 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
                text: aba.pedais[index][0]; color: it.on ? "black" : "white"
                font.pixelSize: (text.length > 13 ? 23 : 26) * aba.k; font.letterSpacing: text.length > 13 ? 1.0 : 1.8   // v10b: nomes longos nao encostam no ">"
            }
            Text {
                anchors.right: parent.right; anchors.rightMargin: 14 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
                text: ">"; color: it.on ? "black" : "white"; font.pixelSize: 26 * aba.k; font.bold: true
            }
        }
    }

    // v10b: Custom IR nativo, logo abaixo do BASS (e da lista dele, quando aberta)
    MouseArea {
        id: atCi
        width: aba.width; height: aba.bh
        readonly property bool on: pressed || aba.sel === aba.ci
        onClicked: if (aba.p) { var i = aba.p.ix(aba.ci); if (i >= 0) aba.p.itemSelected(i) }
        Rectangle { anchors.fill: parent; color: aba.botao(false, atCi.on) }
        Rectangle { width: 6 * aba.k; height: parent.height; color: "#c8ff3a"; visible: !atCi.on }   // v10b: beirada colorida como NAM e BASS
        Text {
            x: 20 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: "CUSTOM IR"; color: atCi.on ? "black" : "white"
            font.pixelSize: 28 * aba.k; font.letterSpacing: 1.8
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 14 * aba.k; height: parent.height; verticalAlignment: Text.AlignVCenter
            text: ">"; color: atCi.on ? "black" : "white"; font.pixelSize: 26 * aba.k; font.bold: true
        }
    }
}
