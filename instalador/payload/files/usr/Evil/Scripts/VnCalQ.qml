// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10 Claude 20/12/2026] Starcz CalQ (no Graphic EQ): tela no estilo Starcz. Lo = prateleira 100 Hz, Hi = prateleira 3,3 kHz,
// medios em sino 240 / 750 / 2200 Hz; GAIN = volume de saida.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#2fc6e0"
    fs: 1.6
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Graphic EQ"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"LoGain":1,"LoMidGain":2,"MidGain":3,"HiMidGain":4,"HiGain":5,"Gain":6}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // [v12] posicao no seletor fisico (ParamName lido na MX5)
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

    rows: [
        { h: 150, wsum: 5, items: [ k("LO", "LoGain", db), k("240", "LoMidGain", db), k("750", "MidGain", db), k("2.2K", "HiMidGain", db), k("HI", "HiGain", db) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("GAIN", "Gain", db) ] }
    ]
}
