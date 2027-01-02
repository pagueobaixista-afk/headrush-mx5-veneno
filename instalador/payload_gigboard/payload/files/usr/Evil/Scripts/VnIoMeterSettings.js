// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
.pragma library

var path = "/tmp/mx5_io_meter_bancada";

function read(api) {
    return String(api.getTextFromFile(path) || "").trim() === "1";
}

function write(api, enabled) {
    api.writeToFile(path, enabled ? "1" : "0");
    return read(api);
}
