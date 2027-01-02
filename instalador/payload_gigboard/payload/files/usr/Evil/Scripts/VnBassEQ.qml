// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Starcz Simple EQ (no Bass EQ): EQ de 1 banda. FREQ 1..10 -> 40 Hz..5 kHz (log);
// abaixo de ~60 Hz vira prateleira de grave, acima de ~3 kHz prateleira de agudo. DEEP = estreito, SHALLOW = largo.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#f0c83a"
    fs: 1.6
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Bass EQ"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function p_sl(n, s) { var m = {"Level":1,"Frequency":2,"Q":3}; return m[n] !== undefined ? m[n] : (s === undefined ? -1 : s); }   // posicao no seletor fisico (ParamName lido na MX5)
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

    function hz(v) { var f = 40 * Math.pow(125, (Math.max(1, Math.min(10, v)) - 1) / 9);
        var s = f < 1000 ? Math.round(f) + " Hz" : (f / 1000).toFixed(1) + " kHz";
        return f < 60 ? s + " SHELF" : f > 3000 ? s + " SHELF" : s; }
    rows: [
        { h: 72, wsum: 1, strip: true, items: [ k("LEVEL", "Level", db) ] },
        { h: 72, wsum: 1, strip: true, items: [ k("FREQ", "Frequency", function (v) { return hz(v); }) ] },
        { h: 72, wsum: 1, strip: true, items: [ sw("Q", "Q", ["WIDE", "NARROW"]) ] }
    ]
}
