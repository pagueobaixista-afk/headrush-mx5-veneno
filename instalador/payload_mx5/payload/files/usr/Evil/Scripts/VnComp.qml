// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Starcz Comp (no Side Comp): 5 topologias por rig no Knee nativo (0..15 = VCA; acima, OPTO/FET/3-BAND/PARALLEL).
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#f0c83a"
    fs: 1.3
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Side Comp"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Threshold":1,"Attack":2,"Gain":3,"Ratio":4,"Release":5,"Knee":6}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }
    function k(label, n, fmt, w) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }
    function rawKnee() { var t = c("Knee"); if (!t) return 2.7; var v = Number(t.unnormalized !== undefined ? t.unnormalized : t.value * 30.0); return Math.max(0, Math.min(30, v)); }
    function compMode() { var v = rawKnee(); return v <= 15.0 ? 0 : 1 + Math.min(3, Math.floor((v - 15.0) / 3.75)); }
    function kneeDb() { var v = rawKnee(), m = compMode(); return Math.max(0, Math.min(12.0, m === 0 ? v : (v - 15.0 - 3.75 * (m - 1) - 0.25) * 12.0 / 3.25)); }
    function writeKnee(mode, kdb) {
        var t = c("Knee"); if (!t || t.editable === false) return;
        var m = Math.max(0, Math.min(4, mode));
        var d = Math.max(0, Math.min(12.0, kdb));
        t.value = Math.max(0, Math.min(1, (m === 0 ? d : 15.0 + 3.75 * (m - 1) + 0.25 + d * 3.25 / 12.0) / 30.0));
    }

    rows: [
        { h: 58, wsum: 1, items: [
            { kind: "switch", label: "TYPE", w: 1, options: ["VCA", "OPTO", "FET", "3-BAND", "PARALLEL"],
              index: function () { return p.compMode(); },
              pick: function (i) { p.writeKnee(i, p.kneeDb()); } } ] },
        { h: 56, wsum: 2, items: [ k("THRESH", "Threshold"), k("RATIO", "Ratio") ] },
        { h: 56, wsum: 2, items: [ k("ATTACK", "Attack"), k("RELEASE", "Release") ] },
        { h: 56, wsum: 2, items: [
            { kind: "knob", label: "KNEE", w: 1, slot: -1,
              text: function () { return p.c("Knee") ? p.kneeDb().toFixed(1) + " dB" : "--"; },
              pos: function () { return p.kneeDb() / 12.0; },
              set: function (v) { p.writeKnee(p.compMode(), Math.max(0, Math.min(1, v)) * 12.0); } },
            k("GAIN", "Gain") ] }
    ]
}
