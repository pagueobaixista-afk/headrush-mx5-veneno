// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10 Claude 20/12/2026] Starcz Boo Booster (no White Boost): tela no padrao Starcz.
// GAIN: 0-33% LINE (0..+9 dB limpo), 34-67% JFET, 68-100% TUBE DI. BASS e TREBLE: flat no meio. VOLUME: 50% = 0 dB.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#E8501F"
    fs: 1.6
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "White Boost"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Gain":1,"Treble":2,"Bass":3,"Volume":4}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
    function k(label, n, fmt, w) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }
    function sw(label, n, opts, w) { return { kind: "switch", label: label, w: w || 1, options: opts,
        index: function () { var t = c(n); return t ? t.index : -1; },
        pick: function (i) { var t = c(n); if (t) t.index = i; } }; }
    function st(label, n, opts, w) { return { kind: "step", label: label, w: w || 1, slot: p_sl(n),
        text: function () { var t = c(n); return t && t.index >= 0 && t.index < opts.length ? opts[t.index] : "--"; },
        prev: function () { var t = c(n); if (t) t.index = (t.index + opts.length - 1) % opts.length; },
        next: function () { var t = c(n); if (t) t.index = (t.index + 1) % opts.length; } }; }
    function db(v) { return (v > 0.05 ? "+" : "") + v.toFixed(1) + " dB"; }

    function gz(v) { return v <= 33 ? "LINE +" + (v * 9 / 33).toFixed(1) + " dB" : v <= 67 ? "JFET " + Math.round((v - 33) * 100 / 34) + "%" : "TUBE DI " + Math.round((v - 67) * 100 / 33) + "%"; }
    function bz(v) { return v < 48 ? "LOW CUT " + Math.round((50 - v) * 2) + "%" : v <= 52 ? "FLAT" : "+" + ((v - 50) * 0.24).toFixed(1) + " dB"; }
    function tz(v) { return v < 48 ? "DARK " + (-3 + v * 0.06).toFixed(1) + " dB" : v <= 52 ? "FLAT" : "AIR +" + ((v - 50) * 0.2).toFixed(1) + " dB"; }
    function vz(v) { var d = -12 + v * 0.24; return (d > 0.05 ? "+" : "") + d.toFixed(1) + " dB"; }
    rows: [
        { h: 56, wsum: 1, strip: true, items: [ k("GAIN", "Gain", function (v) { return gz(v); }) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("BASS", "Bass", function (v) { return bz(v); }) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("TREBLE", "Treble", function (v) { return tz(v); }) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("VOLUME", "Volume", function (v) { return vz(v); }) ] }
    ]
}
