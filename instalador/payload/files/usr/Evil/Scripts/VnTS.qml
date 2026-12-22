// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10] linha CLEAN mais curta (wsum 1.4) para terminar antes do CANCEL (MX5 e Pedalboard).
// [v2] MODE com GREEN (Green JRC-OD de fabrica, Legacy).
// TS Starcz (no Green JRC-OD): WDF 3 estagios @ 4x OS + Tone nodal exato Yeh 2007 + modos 808/ASYM/FAT e CLEAN OFF/SUB/30%.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#2ecc40"
    fs: 1.6
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Green JRC-OD"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Drive":1,"Tone":2,"Level":3}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
    function k(label, n, fmt, w) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }

    readonly property string cf: "/media/az01-internal/Evil/mx5mod_ts_cfg"
    property int modo: { var s = (Evil.getTextFromFile(cf) || "0 0").trim().split(/\s+/); var v = parseInt(s[0]); return (v >= 0 && v <= 3) ? v : 0; }
    property int clean: { var s = (Evil.getTextFromFile(cf) || "0 0").trim().split(/\s+/); var v = parseInt(s[1]); return (v >= 0 && v <= 2) ? v : 0; }
    function grava() { Evil.writeToFile(cf, String(modo) + " " + String(clean)); }
    function poeModo(i) { modo = i; grava(); }
    function poeClean(i) { clean = i; grava(); }

    rows: [
        { h: 54, wsum: 1, strip: true, items: [ k("DRIVE", "Drive", function (v) { return Math.round(v) + "%"; }) ] },
        { h: 54, wsum: 1, strip: true, items: [ k("TONE", "Tone", function (v) { return v < 42 ? "DARK " + Math.round(v) + "%" : v > 58 ? "BRIGHT " + Math.round(v) + "%" : "MID " + Math.round(v) + "%"; }) ] },
        { h: 54, wsum: 1, strip: true, items: [ k("LEVEL", "Level", function (v) { return Math.round(v) + "%"; }) ] },
        { h: 58, wsum: 1, items: [
            { kind: "switch", label: "MODE", w: 1, options: ["808", "ASYM", "FAT", "GREEN"],
              index: function () { return p.modo; }, pick: function (i) { p.poeModo(i); } } ] },
        { h: 58, wsum: 1.4, items: [
            { kind: "switch", label: "CLEAN", w: 1, options: ["OFF", "SUB", "30%"],
              index: function () { return p.clean; }, pick: function (i) { p.poeClean(i); } } ] }
    ]
}
