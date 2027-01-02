// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
.pragma library

var path = "/tmp/mx5_rig_status_bancada";

function read(api) {
    var mode = String(api.getTextFromFile(path) || "").trim();
    if (mode === "off" || mode === "0")
        return "off";
    return mode === "tap" ? "tap" : "on";
}

function advance(api) {
    var mode = read(api);
    var next = mode === "off" ? "on" : mode === "on" ? "tap" : "off";
    api.writeToFile(path, next);
    return read(api);
}
