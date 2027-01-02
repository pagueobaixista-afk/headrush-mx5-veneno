// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Tynder (no Anxiety OD): overdrive de baixo moderno com crossover paralelo LR2 @ 140 Hz,
// saturacao dual-stage @ 4x OS e chave nativa Hi-Lo salva por rig (TIGHT LP / RAW HP).
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#ff8c2a"
    fs: 1.6
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Anxiety OD"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Drive":1,"Tone":2,"Level":3}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // posicao no seletor fisico (ParamName lido na MX5)
    function k(label, n, fmt, w) { return { kind: "knob", label: label, w: w || 1, slot: p_sl(n),
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (t && t.editable !== false) t.value = v; } }; }
    function sw(label, n, opts, w, map) { return { kind: "switch", label: label, w: w || 1, options: opts,
        index: function () { var t = c(n); return !t ? -1 : map ? map.indexOf(t.index) : t.index; },
        pick: function (i) { var t = c(n); if (t) t.index = map ? map[i] : i; } }; }
    rows: [   // 3 tiras na largura toda (melhor no toque) + chave de modo
        { h: 56, wsum: 1, strip: true, items: [ k("DRIVE", "Drive", function (v) { return Math.round(v) + "%"; }) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("TONE", "Tone", function (v) { return v < 45 ? "DARK " + Math.round(v) + "%" : v > 55 ? "CLANK " + Math.round(v) + "%" : "MID " + Math.round(v) + "%"; }) ] },
        { h: 56, wsum: 1, strip: true, items: [ k("LEVEL", "Level", function (v) { return Math.round(v) + "%"; }) ] },
        { h: 56, wsum: 1, strip: true, items: [ sw("MODE", "Hi-Lo", ["TIGHT (LP)", "RAW (HP)"], 1) ] }
    ]
}
