// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Gerencia cor inicial de blocos Starcz e isolamento do AO900 (sem vincular/adicionar Cab).
var AO_PRESETS = [
    "AO900 01 R2", "AO900 02 Clean", "AO900 03 Slap", "AO900 04 Vintage", "AO900 05 Edge",
    "AO900 06 Alpha", "AO900 07 Omega", "AO900 08 Bite", "AO900 09 Growl", "AO900 10 Metal"
];

function instances(engine) {
    var present = {};
    for (var slot = 1; slot <= 11; ++slot) {
        var prop = engine.getProperty("/Engine/Patch/Chain/ModuleType" + slot);
        if (prop && prop.translator)
            present[prop.translator.string] = true;
    }
    return present;
}

function slotSnapshot(engine) {
    var snap = {};
    for (var slot = 1; slot <= 11; ++slot) {
        var prop = engine.getProperty("/Engine/Patch/Chain/ModuleType" + slot);
        snap[slot] = prop && prop.translator ? String(prop.translator.string) : "";
    }
    return snap;
}

function isAoSelection(panel, level, item) {
    if (item < 0 || !panel)
        return false;
    if (panel.vw && panel.vw.namItem && String(panel.vw.namItem).indexOf("AO900") === 0)
        return level >= 1;
    if (typeof panel.ix === "function") {
        for (var i = 0; i < AO_PRESETS.length; ++i) {
            if (panel.ix(AO_PRESETS[i]) === item)
                return true;
        }
    }
    if (panel.mo === "Amp" && panel.cn && String(panel.cn).indexOf("AO900") === 0)
        return true;
    return false;
}

function isAoActive(engine) {
    var freq = engine.getProperty("/Engine/Patch/Amp/MidFreq");
    var rate = engine.getProperty("/Engine/Patch/Amp/TremSpeed");
    var kind = engine.getProperty("/Engine/Patch/Amp/Type");
    freq = freq && freq.translator;
    rate = rate && rate.translator;
    kind = kind && kind.translator;
    return !!(freq && rate && kind &&
              Number(freq.unnormalized) === 2277 &&
              Math.abs(Number(rate.unnormalized) - 3.73) < 0.001 &&
              kind.index === 46);
}

function choose(engine, page, panel, level, item) {
    var addingPitch = item >= 0 && (level === 2 || panel.ix("Pitch Delay") === item ||
                                    panel.ix("Pitch Delay 2") === item);
    var previous = addingPitch ? instances(engine) : null;

    var aoSel = isAoSelection(panel, level, item);
    var prevSlots = aoSel ? slotSnapshot(engine) : null;
    var cabLinkProp = aoSel ? engine.getProperty("/Engine/AudioCtrl/OtherSettings/CabLink") : null;
    var cabLink = cabLinkProp && cabLinkProp.translator ? cabLinkProp.translator : null;
    var savedCabIdx = cabLink && cabLink.index !== undefined ? cabLink.index : -1;
    var savedCabState = cabLink && cabLink.state !== undefined ? cabLink.state : false;

    if (aoSel && cabLink) {
        if (cabLink.index !== undefined)
            cabLink.index = 0;
        else if (cabLink.state !== undefined)
            cabLink.state = false;
    }

    page.itemSelected(level, item);

    if (!addingPitch && !aoSel)
        return;

    Qt.callLater(function () {
        if (addingPitch) {
            var current = instances(engine);
            ["Pitch Delay", "Pitch Delay 2"].forEach(function (name) {
                if (current[name] && !previous[name]) {
                    var colour = engine.getProperty("/Engine/Patch/" + name + "/Colour");
                    if (colour && colour.translator)
                        colour.translator.index = 3;
                }
            });
        }
        if (aoSel) {
            if (isAoActive(engine) && prevSlots) {
                for (var slot = 1; slot <= 11; ++slot) {
                    var p = engine.getProperty("/Engine/Patch/Chain/ModuleType" + slot);
                    var now = p && p.translator ? String(p.translator.string) : "";
                    if ((now === "Cab" || now === "Cab 2") &&
                        prevSlots[slot] !== "Cab" && prevSlots[slot] !== "Cab 2") {
                        p.translator.index = 0;
                    }
                }
            }
            if (cabLink) {
                if (savedCabIdx >= 0 && cabLink.index !== undefined)
                    cabLink.index = savedCabIdx;
                else if (cabLink.state !== undefined)
                    cabLink.state = savedCabState;
            }
        }
    });
}
