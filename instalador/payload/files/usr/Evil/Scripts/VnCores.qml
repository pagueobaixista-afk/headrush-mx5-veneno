// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10 Claude 20/12/2026] Cor Starcz automatica: quando um pedal NOVO entra num slot (tipo que nao estava no rig),
// a cor do bloco (/Engine/RedirCtrl/ModuleColourN) vai para a cor da categoria. Troca de rig, mover bloco e
// copia do mesmo tipo nao mexem; cor escolhida depois pelo usuario fica. Tabela: Drive Orange, EQ/Comp Yellow,
// NAM/Amp/Cab/IR Red, Pitch/Synth Pink, Delay Blue, Reverb Purple.
import QtQuick 2.2
Item {
    id: cores
    width: 0; height: 0
    // indices do enum Colour: 0 Off 1 Green 2 Dark Green 3 Yellow 4 Orange 5 Red 6 Pink 7 Purple 8 Blue 9 Light Blue 10 White 11 Grey 12 Turquoise 13 Black
    readonly property var mapa: {
        "Green JRC-OD": 4, "Anxiety OD": 4, "B Dist 7000": 4, "Tri Fuzz": 4, "Pitch Delay": 4, "White Boost": 4,
        "Graphic EQ": 3, "Side Comp": 3, "Para EQ": 3, "Bass EQ": 3,
        "8-Bit Crush": 5, "Ring Mod": 5, "Amp": 5, "Cab": 5, "IR": 5, "IR (1024)": 5,
        "Panner": 6, "Smart Harm": 6,
        "AIR Delay": 8,
        "Party Verb": 7
    }
    property var antes: []
    function tipo(i) { var p = Evil.getProperty("/Engine/Patch/Chain/ModuleType" + i); return p && p.translator ? String(p.translator.string) : null; }
    function base(s) { return String(s).replace(/ 2$/, ""); }
    function ler() { var a = []; for (var i = 1; i <= 16; ++i) { var t = tipo(i); if (t === null) break; a.push(t); } return a; }
    Timer {
        interval: 700; repeat: true; running: true
        onTriggered: {
            var agora = cores.ler();
            if (cores.antes.length !== agora.length) { cores.antes = agora; return; }
            var mud = [];
            for (var i = 0; i < agora.length; ++i) if (agora[i] !== cores.antes[i]) mud.push(i);
            if (mud.length === 1) {
                var k = mud[0], novo = agora[k], b = cores.base(novo);
                var existia = false;
                for (var j = 0; j < cores.antes.length; ++j) if (cores.antes[j] === novo) existia = true;   // [v11.11] mover bloco mantem o nome; copia nova ("X 2") ganha cor
                if (!existia && cores.mapa.hasOwnProperty(b)) {
                    var c = Evil.getProperty("/Engine/RedirCtrl/ModuleColour" + (k + 1));
                    if (c && c.translator) c.translator.index = cores.mapa[b];
                }
            }
            cores.antes = agora;
        }
    }
}
