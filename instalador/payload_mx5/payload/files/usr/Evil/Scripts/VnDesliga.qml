// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Tela de desligar sem imagem (padrao Starcz): so fundo preto e texto, nada de JPG para
// decodificar na partida. O main.qml continua carregando este arquivo no lugar do "POWERING OFF...".
import QtQuick 2.2
Rectangle { anchors.fill: parent; color: "black"
    Text { anchors.centerIn: parent; text: "VENENO - POWERING OFF"; color: "#8a8f98"; font.pixelSize: 26; font.letterSpacing: 4 } }
