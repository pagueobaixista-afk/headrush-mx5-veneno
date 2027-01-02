// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Heavy Dist no bloco AIR Filter. Mapa igual ao do motor (hook_snippet_novos6.hpp): cada botao = posicao 0..1 do parametro nativo.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#ff3b3b"
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "AIR Filter"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function v(n) { var t = c(n); return t ? Number(t.value) : 0; }
    function pot(label, n, slot) { return { kind: "knob", label: label, w: 1, slot: slot,
        pos: function () { return p.v(n); },
        set: function (x) { var t = c(n); if (t && t.editable !== false) t.value = Math.max(0, Math.min(1, x)); },
        text: function () { return c(n) ? Math.round(100 * p.v(n)) + "%" : "--"; } }; }
    function sel(label, n, opts, w, cont) { return { kind: "switch", label: label, w: w, options: opts,
        index: function () { var t = c(n); if (!t) return -1; return Math.min(opts.length - 1, cont ? Math.floor(Number(t.value) * opts.length) : t.index); },
        pick: function (i) { var t = c(n); if (!t) return; if (cont) t.value = (i + 0.5) / opts.length; else t.index = i; } }; }
    Timer { interval: 400; repeat: true; running: p.visible; onTriggered: { var t = p.c("LFOSync"); if (t && t.index === 1) t.index = 0; } }   // SYNC nativo mexe num botao nosso: fica desligado
    rows: [
        { h: 82, wsum: 4, items: [ sel("MODE", "Mode", ["RAT", "STACK", "SAW"], 3, false), pot("VOLUME", "LFORate", 7) ] },
        { h: 78, wsum: 4, items: [ pot("DRIVE", "Fat", 3), pot("BLEND", "Mix", 4), pot("FILTER", "Freq", 1), pot("CLIP", "Reso", 2) ] },
        { h: 74, wsum: 2, items: [ pot("LOW", "LFODepth", 8), pot("HIGH", "Gain", 5) ] }
    ]
}
