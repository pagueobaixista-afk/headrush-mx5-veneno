// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.11 Claude 20/12/2026] Drop Starcz no seletor fisico: 1 clique = 1 semitom.
// O encoder anda o Depth do Panner de 1 em 1%; o DROP/CAPO tem 24 passos (Depth = passo/23). Quando o valor sai da
// grade, pula para o passo vizinho na direcao do giro. Vale para "Panner" e "Panner 2".
// Starcz Delay (AIR Delay): MODE = FdbkResoFreq; 9 modos nos Hz da tela (curva nativa Hz = 100 + 9900*v^2).
import QtQuick 2.2
Item {
    id: sn
    width: 0; height: 0
    property var ult: ({})
    function pc(n) { return Math.round(n * 100 / 23); }   // Depth so aceita % inteiro: passo n = round(n*100/23) %
    function um(nome) {
        var e = Evil.getProperty("/Engine/Patch/" + nome + "/Depth"); var t = e && e.translator ? e.translator : null;
        if (!t) { delete sn.ult[nome]; return; }
        var u = Math.round(Number(t.value) * 100), r = Math.round(u * 0.23);
        if (sn.ult[nome] === undefined || Math.abs(u - sn.pc(r)) < 0.6) { sn.ult[nome] = r; return; }
        var a = sn.ult[nome], n = Math.max(0, Math.min(23, a + (u > sn.pc(a) ? 1 : -1)));
        sn.ult[nome] = n; t.value = sn.pc(n) / 100;
    }
    readonly property var dHz: [130, 230, 400, 680, 1080, 1980, 3550, 6600, 9600]
    function dv(i) { return Math.sqrt((sn.dHz[i] - 100) / 9900); }
    function del(nome) {
        var e = Evil.getProperty("/Engine/Patch/" + nome + "/FdbkResoFreq"); var t = e && e.translator ? e.translator : null;
        var k = "D" + nome; if (!t) { delete sn.ult[k]; return; }
        var v = Number(t.value), r = 0, hz = Math.round(100 + 9900 * v * v);   // [v12] o seletor anda em Hz: qualquer Hz fora da grade = 1 clique
        for (var i = 1; i < 9; ++i) if (Math.abs(v - sn.dv(i)) < Math.abs(v - sn.dv(r))) r = i;
        if (sn.ult[k] === undefined || Math.abs(hz - sn.dHz[r]) <= 1) { sn.ult[k] = r; return; }
        var a = sn.ult[k], n = Math.max(0, Math.min(8, a + (v > sn.dv(a) ? 1 : -1)));
        sn.ult[k] = n; t.value = sn.dv(n);
    }
    Timer { interval: 60; repeat: true; running: true; onTriggered: { sn.um("Panner"); sn.um("Panner 2"); sn.del("AIR Delay"); sn.del("AIR Delay 2"); } }
}
