// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Drop Starcz no seletor fisico: 1 clique = 1 semitom.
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
        // salto grande = rig/preset aberto: vai para o passo mais perto; so desvio pequeno e clique do seletor
        var a = sn.ult[nome], n = Math.abs(u - sn.pc(a)) > 2 ? Math.max(0, Math.min(23, r)) : Math.max(0, Math.min(23, a + (u > sn.pc(a) ? 1 : -1)));
        sn.ult[nome] = n; t.value = sn.pc(n) / 100;
    }
    readonly property var dHz: [130, 230, 400, 680, 1080, 1980, 3550, 6600, 9600]
    function dv(i) { return Math.sqrt((sn.dHz[i] - 100) / 9900); }
    function tr(p) { var e = Evil.getProperty(p); return e && e.translator ? e.translator : null; }
    // clique do seletor muda so o MODE; abrir rig ou preset muda tambem os outros controles. O tamanho do salto nao
    // serve para separar os dois: na v13.8 um clique maior que 60 Hz que ainda ficava perto do modo atual era desfeito.
    function outros(b) { var s = "", l = ["Feedback", "Mix", "Ratio", "FdbkHighCut"]; for (var i = 0; i < 4; ++i) { var t = sn.tr(b + l[i]); s += (t ? t.value : "-") + "|"; } return s; }
    function del(nome) {
        var b = "/Engine/Patch/" + nome + "/", t = sn.tr(b + "FdbkResoFreq"), k = "D" + nome;
        if (!t) { delete sn.ult[k]; return; }
        var v = Number(t.value), hz = 100 + 9900 * v * v, r = 0, x = sn.outros(b), o = sn.ult[k];
        for (var i = 1; i < 9; ++i) if (Math.abs(v - sn.dv(i)) < Math.abs(v - sn.dv(r))) r = i;
        if (!o) { sn.ult[k] = { m: r, hz: hz, x: x, p: 0 }; return; }
        if (Math.abs(hz - o.hz) < 0.5) { o.p = 0; o.x = x; return; }
        if (Math.abs(hz - sn.dHz[r]) < 0.5) { o.m = r; o.hz = hz; o.x = x; o.p = 0; return; }   // ja esta na grade: toque na tela ou rig aberto
        if (r === o.m && ++o.p < 3) return;   // espera ~120 ms: os outros controles do rig podem chegar depois
        var n = r === o.m && x === o.x ? Math.max(0, Math.min(8, o.m + (hz > o.hz ? 1 : -1))) : r;
        t.value = sn.dv(n); v = Number(t.value);
        o.m = n; o.hz = 100 + 9900 * v * v; o.x = x; o.p = 0;
    }
    Timer { interval: 60; repeat: true; running: true; onTriggered: { sn.um("Panner"); sn.um("Panner 2"); sn.del("AIR Delay"); sn.del("AIR Delay 2"); } }
}
