// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Nivel de entrada (borda esquerda) e de saida (borda direita, L e R lado a lado), sempre visivel na tela do rig, abaixo da barra superior.
import QtQuick 2.2

Item {
    id: meters
    anchors.fill: parent
    readonly property real k: width / 800
    property var props: []
    property var niveis: [0, 0, 0]
    property var picos: [0, 0, 0]
    readonly property int tela: width > 1000 ? 800 : 480
    readonly property int topo: Math.round(48 * k)
    readonly property int fina: Math.round(3 * k)

    function posicao(prop) { // -60..0 dB vira 0..1
        var db = prop && prop.translator ? parseFloat(prop.translator.string) : NaN;
        return isNaN(db) ? 0 : Math.max(0, Math.min(1, (db + 60) / 60));
    }

    function prepara() {
        props = ["Input", "OutputL", "OutputR"].map(function (n) {
            var base = "/Engine/" + (n === "Input" ? "InputMeter" : "OutputMeter" + n.charAt(6)) + "/";
            return [Evil.getProperty(base + "Current"), Evil.getProperty(base + "Peak")];
        });
    }

    function atualiza() {
        if (props.length !== 3)
            prepara();
        var v = [0, 1].map(function (c) {
            return props.map(function (p) { return posicao(p[c]); });
        });
        niveis = v[0];
        picos = v[1];
    }

    Timer {
        interval: 100
        running: meters.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: meters.atualiza()
    }

    Item { // no nivel da pagina, comeca abaixo da barra superior; sem area de toque
        parent: meters.parent && meters.parent.parent ? meters.parent.parent.parent : null
        visible: meters.visible
        z: 201
        y: meters.topo
        width: meters.width
        height: meters.tela - meters.topo

        Repeater {
            model: 3
            Rectangle {
                id: barra
                readonly property real nivel: meters.niveis[index]
                readonly property real pico: meters.picos[index]
                x: index ? meters.width - (3 - index) * (width + meters.k) : meters.k
                width: index ? meters.fina : 2 * meters.fina
                height: parent.height
                color: "#171819"
                Rectangle {
                    width: parent.width
                    height: Math.round(parent.height * barra.nivel)
                    anchors.bottom: parent.bottom
                    color: barra.nivel > 0.95 ? "#E04040" : index ? "#FF8C1A" : barra.nivel > 0.8 ? "#FFBB4A" : "#44F512"
                }
                Rectangle {
                    visible: barra.pico > 0
                    width: parent.width
                    height: 2
                    y: (parent.height - height) * (1 - barra.pico)
                    color: barra.pico > 0.95 ? "#E04040" : "white"
                }
            }
        }
    }
}
