// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Drop Starcz (no Panner): DROP/CAPO em destaque (24 passos, -12..+12), MIX (chave SYNC) e os 4 ajustes.
import QtQuick 2.2
VnPanel {
    id: p
    VnDropSnap { }   // 1 clique do seletor = 1 semitom tambem com a tela aberta
    accent: "#7dff5a"
    property string mod: blockPage && blockPage.moduleTypeProp && blockPage.moduleTypeProp.translator ? blockPage.moduleTypeProp.translator.string : "Panner"
    function c(n) { var e = Evil.getProperty("/Engine/Patch/" + mod + "/" + n); return e && e.translator ? e.translator : null; }
    function u(n) { var t = c(n); return t ? Number(t.unnormalized !== undefined ? t.unnormalized : t.value) : 0; }
    function k(label, n, fmt, w, slot) { return { kind: "knob", label: label, w: w || 1, slot: slot === undefined ? -1 : slot,
        text: function () { var t = c(n); return !t ? "--" : fmt ? fmt(u(n), t) : String(t.string); },
        pos: function () { var t = c(n); return t ? t.value : 0; },
        set: function (v) { var t = c(n); if (!t) return;
            if (t.editable !== false) { t.value = v; return; }
            // TCHUG (Pan do Panner) vem com editable=false quando o DROP (Depth) > 0: o Evil recusa
            // a escrita direta. O espelho do encoder (ParamRedirected<slot>) aceita; so escreve se ele
            // mostra o mesmo parametro (mesmo texto), para nunca mexer em outro controle.
            var r = slot >= 0 ? Evil.getProperty("/Engine/RedirCtrl/ParamRedirected" + slot) : null;
            r = r && r.translator;
            if (r && r.editable !== false && String(r.string) === String(t.string)) r.value = v; } }; }
    function sw(label, n, opts, w, map) { return { kind: "switch", label: label, w: w || 1, options: opts,
        index: function () { var t = c(n); return !t ? -1 : map ? map.indexOf(t.index) : t.index; },
        pick: function (i) { var t = c(n); if (t) t.index = map ? map[i] : i; } }; }
    function db(v) { var x = Math.abs(v) < 0.05 ? 0 : v; return (x > 0 ? "+" : "") + x.toFixed(1) + " dB"; }

    function idx() { return Math.max(0, Math.min(23, Math.round(u("Depth") * 0.23))); }
    function semis() { var i = idx(); return i < 12 ? i - 12 : i - 11; }
    function setIdx(i) { var t = c("Depth"); if (t) t.value = Math.max(0, Math.min(23, i)) / 23; }
    function mixOn() { var t = c("Sync"); return t ? Number(t.value) > 0.5 : false; }
    property var nomes: ["","1/2 step","1 step","1.5 steps","2 steps","2.5 steps","3 steps","3.5 steps","4 steps","4.5 steps","5 steps","5.5 steps","1 octave"]
    rows: [
        { h: 112, wsum: 4, items: [
            { kind: "step", label: "DROP / CAPO", w: 2, slot: 5,
              text: function () { var s = p.semis(); return (s > 0 ? "+" : "") + s + " ST"; },
              sub: function () { var s = p.semis(); return p.nomes[Math.abs(s)] + (s < 0 ? " down" : " up"); },
              prev: function () { p.setIdx(p.idx() - 1); }, next: function () { p.setIdx(p.idx() + 1); } },
            { kind: "switch", label: "MIX", w: 1, options: ["100%", "+CLEAN"],
              index: function () { return c("Sync") ? (p.mixOn() ? 1 : 0) : -1; },
              pick: function (i) { var t = c("Sync"); if (t) t.value = i ? 1 : 0; } },
            k("LEVEL", "Delay", function (v) { return p.db(v / 2500); }, 1, 3) ] },
        { h: 112, wsum: 3, items: [
            k("TIMBRE", "Shape", function (v) { return Math.round(v) + "%"; }, 1, 4),
            k("TCHUG", "Pan", function (v) { return Math.round(v / 2 + 50) + "%"; }, 1, 1),
            k("TIGHT", "Rate", function (v) { return p.mixOn() ? "OFF (MIX)" : v > 0.1001 ? Math.round(Math.log(v * 10) / 0.047875) + "%" : "OFF"; }, 1, 2) ] }
    ]
}
