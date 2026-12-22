// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// Starcz Verb v2.1 (no Party Verb): tela na estetica oficial Starcz (VnPanel) com seletor dos 21 modos,
// indicador de FREEZE no Infinite (Time > 94%), GAIN em dB (80% = 0.0 dB) e chave TAILS.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#b58cff"
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Party Verb"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Time":1,"Gain":2,"Width":3,"Damp":4,"Mix":5}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
    function k(label, n, fmt, w, slot) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n, slot),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }
    function sw(label, n, opts, w) { return { kind: "switch", label: label, w: w || 1, options: opts,
        index: function () { var t = c(n); return !t ? -1 : (t.index !== undefined ? t.index : (t.value >= 0.5 ? 1 : 0)); },
        pick: function (i) { var t = c(n); if (t) { if (t.index !== undefined) t.index = i; else t.value = i; } } }; }

    readonly property var modeNames: [
        "DYN HALL", "STUDIO ROOM", "TIGHT ROOM", "CHAMBER",
        "PLATE", "WARM PLATE", "GOLD PLATE", "ARENA",
        "LARGE HALL", "DARK HALL", "CATHEDRAL", "63 SPRING",
        "MOD HALL", "DUCKING", "BLOOM", "CLOUD PAD",
        "SHIMMER +OCT", "SHIM +5", "SHIM -OCT", "DUAL SHIM", "INFINITE"
    ]
    readonly property var modeSubs: [
        "FDN 8x8 · STUDIO HALL", "FDN 8x8 · REAL ROOM", "FDN 8x8 · TIGHT AMBIENCE", "FDN 8x8 · WARM CHAMBER",
        "DATTORRO · STUDIO PLATE", "DATTORRO · VINTAGE PLATE", "DATTORRO · BRIGHT PLATE", "FDN 8x8 · BIG ARENA",
        "FDN 8x8 · CONCERT HALL", "FDN 8x8 · HIGH-GAIN HALL", "FDN 8x8 · HUGE CATHEDRAL", "FDN 8x8 · 6-AP SPRING",
        "DATTORRO · 80s MOD HALL", "FDN 8x8 · LEAD DUCKING", "CLOUD 8-STG · SWELL", "CLOUD 8-STG · WORSHIP PAD",
        "CLOUD · +12 ST SHIMMER", "CLOUD · +7 ST FIFTH", "CLOUD · -12 ST SUB", "CLOUD · +12 + +7 DUAL", "CLOUD · TIME > 94% = FREEZE"
    ]

    function curMode() { var t = c("Mode"); return t ? Math.max(0, Math.min(20, t.index)) : 0; }
    function setMode(i) { var t = c("Mode"); if (t) t.index = Math.max(0, Math.min(20, i)); }
    function fmtGain(v, t) {
        var g = t ? t.value : 0.8;
        var db = g <= 0.8 ? (-12 + 15 * g) : (30 * (g - 0.8));
        if (Math.abs(db) < 0.08) return "0.0 dB";
        return (db > 0 ? "+" : "") + db.toFixed(1) + " dB";
    }
    function fmtTime(v, t) {
        var tm = t ? t.value : 0.5;
        if (p.curMode() === 20 && tm > 0.94) return "FREEZE";
        return Math.round(tm * 100) + "%";
    }
    function fmtDamp(v, t) {
        var d = t ? t.value : 0.35;
        var pct = Math.round(d * 100);
        return (pct < 25 ? "BRIGHT " : pct > 70 ? "DARK " : "") + pct + "%";
    }

    rows: [
        { h: 86, wsum: 5, items: [
            { kind: "step", label: "MODE", w: 3.6, slot: -1,
              text: function () { return p.modeNames[p.curMode()]; },
              sub:  function () { return p.modeSubs[p.curMode()]; },
              prev: function () { p.setMode((p.curMode() + 20) % 21); },
              next: function () { p.setMode((p.curMode() + 1) % 21); } },
            sw("TAILS", "Tails", ["OFF", "ON"], 1.4) ] },
        { h: 76, wsum: 3, items: [
            k("TIME", "Time", fmtTime, 1, 1),
            k("DAMP", "Damp", fmtDamp, 1, 5),
            k("MIX", "Mix", function (v, t) { var m = Math.round((t ? t.value : 0) * 100); return m >= 100 ? "KILL DRY" : m + "%"; }, 1, 6) ] },
        { h: 72, wsum: 2, items: [
            k("WIDTH", "Width", function (v, t) { var w = Math.round((t ? t.value : 0) * 100); return w <= 2 ? "MONO" : w + "%"; }, 1, 4),
            k("GAIN", "Gain", fmtGain, 1, 3) ] }
    ]
}
