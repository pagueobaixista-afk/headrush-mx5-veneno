// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v11.10 Claude 20/12/2026] Tela de desligar sem imagem (pedido do Johnny): so fundo preto e texto, nada de JPG para
// decodificar na partida. O main.qml continua carregando este arquivo no lugar do "POWERING OFF...".
import QtQuick 2.2
Rectangle { anchors.fill: parent; color: "black"
    Text { anchors.centerIn: parent; text: "VENENO - POWERING OFF"; color: "#8a8f98"; font.pixelSize: 26; font.letterSpacing: 4 } }
