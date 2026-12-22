// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// Starcz Delay (no AIR Delay): tela na estetica oficial Starcz (VnPanel) com seletor de modo por nome,
// legenda inteligente de RATIO por modo, SYNC/TAP nativo, DUCK em dB e opcao AIR LEGACY.
import QtQuick 2.2
VnPanel {
    id: p
    VnDropSnap { }   // [v11.11] seletor fisico: 1 clique = 1 modo
    accent: "#6ec8ff"
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "AIR Delay"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Delay":1,"Ratio":2,"Mix":3,"Width":4,"Feedback":5,"FdbkHighCut":6,"FdbkResoFreq":7,"FdbkReso":8,"LoCut":9}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
    function k(label, n, fmt, w, slot) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n, slot),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }
    function sw(label, n, opts, w) { return { kind: "switch", label: label, w: w || 1, options: opts,
        index: function () { var t = c(n); return !t ? -1 : (t.index !== undefined ? t.index : (t.value >= 0.5 ? 1 : 0)); },
        pick: function (i) { var t = c(n); if (t) { if (t.index !== undefined) t.index = i; else t.value = i; } } }; }

    readonly property var modeNames: ["DIGITAL CLEAN", "PING-PONG", "VINTAGE TAPE", "ANALOG BBD", "DUAL STEREO", "MULTI-TAP 4", "REVERSE", "AMBIENT DIFF", "AIR LEGACY"]
    readonly property var modeSubs:  ["SIMPLE STUDIO HERMITE", "STEREO L <-> R BOUNCE", "EP-3 / RE-201 + 2ND HEAD", "WARM BBD + CHORUS", "DUOTIME L/R SUBDIV", "4-TAP RHYTHMIC PATTERN", "DUAL HANN -1X REVERSE", "4-STAGE ALLPASS WASH", "AIR DELAY ORIGINAL"]
    // Centros em Hz (100..10000 Hz log) -> deterministico ao salvar/reabrir o rig!
    readonly property var modeHz:    [130, 230, 400, 680, 1080, 1980, 3550, 6600, 9600]
    readonly property var modeEdges: [0.115, 0.238, 0.358, 0.464, 0.588, 0.716, 0.849]

    function curMode() {
        var t = c("FdbkResoFreq"); if (!t) return 4;
        var hz = u("FdbkResoFreq");
        if (hz <= 1.5) hz = 100 + 9900 * t.value * t.value;
        if (hz >= 9200) return 8;
        var norm = Math.max(0, Math.min(1, Math.log(Math.max(100, hz) * 0.01) / (Math.LN10 * 2)));
        var m = 0; while (m < 7 && norm >= p.modeEdges[m]) m++;
        return m;
    }
    function setMode(idx) {
        var t = c("FdbkResoFreq"); if (!t) return;
        idx = Math.max(0, Math.min(8, idx));
        var hz = p.modeHz[idx];
        t.value = Math.sqrt(Math.max(0, Math.min(1, (hz - 100) / 9900)));   // [v11.11] curva nativa do Evil: Hz = 100 + 9900*v^2
    }
    function fmtRatio(v, t) {
        var r = t ? t.value : 0.5;
        var m = p.curMode();
        if (m === 4) {
            if (r < 0.14) return "1/2 L";
            if (r < 0.29) return "1/3T L";
            if (r < 0.44) return "3/4 DOT";
            if (r <= 0.56) return "WIDE +12";
            if (r < 0.71) return "3/4 INV";
            if (r < 0.86) return "1/3T R";
            return "1/2 R";
        }
        if (m === 5) return r < 0.35 ? "EVEN 4" : r < 0.68 ? "GALLOP" : "SWELL";
        if (m === 2) { var d = Math.abs(r - 0.5) * 2; return d < 0.08 ? "1 HEAD" : (r < 0.5 ? "H2 1/2" : "H2 3/4"); }
        if (m === 3) return "MOD " + Math.round(r * 100) + "%";
        if (m === 7) return "DIFF " + Math.round(r * 100) + "%";
        var pct = Math.round((r - 0.5) * 200);
        return (pct > 0 ? "+" : "") + pct + "%";
    }
    function fmtHz(v) { return v >= 1000 ? (v / 1000).toFixed(1) + " kHz" : Math.round(v) + " Hz"; }
    function fmtDuck(v, t) {
        var d = t ? t.value : 0;
        if (d <= 0.08) return "OFF";
        var u0 = (d - 0.08) / 0.92;
        var db = Math.round(19 * (0.2 * u0 + 0.8 * u0 * u0));
        return Math.round(d * 100) + "% (-" + db + "dB)";
    }

    rows: [
        { h: 82, wsum: 5.6, items: [
            { kind: "step", label: "MODE", w: 3.2, slot: 7,
              text: function () { return p.modeNames[p.curMode()]; },
              sub:  function () { return p.modeSubs[p.curMode()]; },
              prev: function () { p.setMode((p.curMode() + 8) % 9); },
              next: function () { p.setMode((p.curMode() + 1) % 9); } },
            sw("SYNC", "Sync", ["OFF", "ON"], 1.2),
            sw("TAILS", "Tails", ["OFF", "ON"], 1.2) ] },
        { h: 78, wsum: 4, items: [
            k("TIME", "Delay", null, 1, 1),
            k("FEEDBACK", "Feedback", function (v, t) { return Math.round((t ? t.value : 0) * 100) + "%"; }, 1, 3),
            k("RATIO", "Ratio", fmtRatio, 1, 4),
            k("MIX", "Mix", function (v, t) { var m = Math.round((t ? t.value : 0) * 100); return m >= 100 ? "KILL DRY" : m + "%"; }, 1, 10) ] },
        { h: 74, wsum: 4, items: [
            k("HI CUT", "FdbkHighCut", fmtHz, 1, 5),
            k("LO CUT", "LoCut", fmtHz, 1, 9),
            k("DUCK", "FdbkReso", fmtDuck, 1, 7),
            k("WIDTH", "Width", function (v, t) { var w = Math.round((t ? t.value : 0) * 100); return w <= 2 ? "MONO" : w + "%"; }, 1, 8) ] }
    ]
}
