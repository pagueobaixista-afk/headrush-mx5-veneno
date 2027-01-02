// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Chorus Pro no bloco Shimmer. Mapa igual ao do motor (hook_snippet_novos6.hpp): cada botao = posicao 0..1 do parametro nativo.
import QtQuick 2.2
VnPanel {
    id: p
    accent: "#5ad1ff"
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Shimmer"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function v(n) { var t = c(n); return t ? Number(t.value) : 0; }
    function pot(label, n, slot) { return { kind: "knob", label: label, w: 1, slot: slot,
        pos: function () { return p.v(n); },
        set: function (x) { var t = c(n); if (t && t.editable !== false) t.value = Math.max(0, Math.min(1, x)); },
        text: function () { return c(n) ? Math.round(100 * p.v(n)) + "%" : "--"; } }; }
    function sel(label, n, opts, w, cont) { return { kind: "switch", label: label, w: w, options: opts,
        index: function () { var t = c(n); if (!t) return -1; return Math.min(opts.length - 1, cont ? Math.floor(Number(t.value) * opts.length) : t.index); },
        pick: function (i) { var t = c(n); if (!t) return; if (cont) t.value = (i + 0.5) / opts.length; else t.index = i; } }; }
    Timer { interval: 400; repeat: true; running: p.visible; onTriggered: { var t = p.c("Sync"); if (t && t.index === 1) t.index = 0; } }   // SYNC nativo mexe num botao nosso: fica desligado
    rows: [
        { h: 82, wsum: 4, items: [ sel("MODE", "Interval", ["70s", "STUDIO", "TRI 80", "BASS"], 4, false) ] },
        { h: 78, wsum: 4, items: [ pot("RATE", "ReverbTime", 3), pot("DEPTH", "Tone", 4), pot("TONE", "HighCut", 5), pot("MIX", "Mix", 7) ] },
        { h: 74, wsum: 2, items: [ pot("CLEAN LOW", "Delay", 2), pot("WIDTH", "Width", 6) ] }
    ]
}
