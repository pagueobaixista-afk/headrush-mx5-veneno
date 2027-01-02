// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Starcz Vintage no bloco Detune (interface Starcz).
// Mapa (igual ao hook_snippet_vintage_detune.hpp): DRIVE=Detune 1, BLEND=Mix, LEVEL=Width, MASTER=Detune 2,
// BASS=Low Cut, LOW MIDS=Delay 2, HIGH MIDS=High Cut, TREBLE=Level, DIST=Voices,
// chaves: Delay 1 (ms) - 1 = LowHz + 3*HighHz + 9*Attack + 27*Grunt (0/1/2 na ordem da tela).
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#ffb458"
    fs: 1.3
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Detune"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function v(n) { var t = c(n); return t ? Number(t.value) : 0; }
    function p_sl(n) { var m = {"Mix":1,"Detune1":2,"Detune2":3,"Voices":4,"Level":5,"Width":6,"Delay1":7,"Delay2":8,"LowCut":9,"HighCut":10}; return m[n] !== undefined ? m[n] : -1; }
    function pot(label, n, eq) { return { kind: "knob", label: label, w: 1, slot: p_sl(n),
        pos: function () { return v(n); },
        set: function (x) { var t = c(n); if (t && t.editable !== false) t.value = Math.max(0, Math.min(1, x)); },
        text: function () { if (!c(n)) return "--"; if (eq) { var d = (v(n) - 0.5) * 24; if (Math.abs(d) < 0.05) d = 0; return (d > 0 ? "+" : "") + d.toFixed(1) + " dB"; } return Math.round(100 * v(n)) + "%"; } }; }
    function code() { var t = c("Delay1"); if (!t) return 40; var k = Math.round(Number(t.unnormalized)) - 1; return Math.max(0, Math.min(80, k)); }
    function digit(d) { return Math.floor(code() / d) % 3; }
    function setDigit(d, i) { var t = c("Delay1"); if (!t) return; var k = code() - digit(d) * d + i * d; t.value = k / 299; }
    function sel(label, d, opts, w) { return { kind: "switch", label: label, w: w, options: opts,
        index: function () { return digit(d); }, pick: function (i) { setDigit(d, i); } }; }
    function dist() { return { kind: "switch", label: "DIST", w: 1, options: ["OFF", "ON"],
        index: function () { var t = c("Voices"); return t ? t.index : 1; },
        pick: function (i) { var t = c("Voices"); if (t) t.index = i; } }; }
    rows: [
        { h: 57, wsum: 4, items: [ pot("DRIVE", "Detune1"), pot("BLEND", "Mix"), pot("LEVEL", "Width"), pot("MASTER", "Detune2") ] },
        { h: 57, wsum: 4, items: [ pot("BASS", "LowCut", true), pot("LOW MIDS", "Delay2", true), pot("HIGH MIDS", "HighCut", true), pot("TREBLE", "Level", true) ] },
        { h: 57, wsum: 2, items: [ sel("LOW MID · Hz", 1, ["250", "500", "1000"], 1), sel("HIGH MID · Hz", 3, ["750", "1500", "3000"], 1) ] },
        { h: 57, wsum: 5, items: [ sel("ATTACK", 9, ["CUT", "FLAT", "BOOST"], 2), sel("GRUNT", 27, ["CUT", "FLAT", "BOOST"], 2), dist() ] }
    ]
}
