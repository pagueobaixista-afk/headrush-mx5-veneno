// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10 Claude 20/12/2026] Starcz ParaEQ (no Para EQ): tela no estilo Starcz, uma linha por banda.
// Banda 1: SHELF = prateleira de grave, CUT = corta-graves 6/12/24 dB; banda 4: SHELF = prateleira de agudo, CUT = corta-agudos.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#b57cff"
    fs: 1.3
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Para EQ"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Gain1":1,"Freq1":2,"Q1":3,"Gain2":4,"Freq2":5,"Q2":6,"Gain3":7,"Freq3":8,"Q3":9,"Gain4":10,"Freq4":11,"Q4":12,"Type1":13,"Type4":14}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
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
    function hz(v) { return v < 1000 ? Math.round(v) + " Hz" : (v / 1000).toFixed(v < 10000 ? 2 : 1) + " kHz"; }
    function db(v) { return (v > 0.05 ? "+" : "") + v.toFixed(1) + " dB"; }

    readonly property var t1: ["LO SHELF", "PEAK", "LOW CUT 6", "LOW CUT 12", "LOW CUT 24", "NOTCH"]
    readonly property var t4: ["HI SHELF", "PEAK", "HI CUT 6", "HI CUT 12", "HI CUT 24", "NOTCH"]
    rows: [
        { h: 56, wsum: 4.6, items: [ st("1", "Type1", t1, 1.6), k("GAIN", "Gain1", db), k("FREQ", "Freq1", hz), k("Q", "Q1") ] },
        { h: 56, wsum: 3.6, items: [ k("2 GAIN", "Gain2", db, 1.6), k("FREQ", "Freq2", hz), k("Q", "Q2")  ] },
        { h: 56, wsum: 3.6, items: [ k("3 GAIN", "Gain3", db, 1.6), k("FREQ", "Freq3", hz), k("Q", "Q3") ] },
        { h: 56, wsum: 4.6, items: [ st("4", "Type4", t4, 1.6), k("GAIN", "Gain4", db), k("FREQ", "Freq4", hz), k("Q", "Q4") ] }
    ]
}
