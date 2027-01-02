// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2
import "VnRigStatusSettings.js" as Setting

Item {
    id: status

    readonly property var pedal: Evil.getProperty("/Engine/GlobalPedalCtrl/PedalAssignment")
    readonly property var tempo: Evil.getProperty("/Engine/TempoCtrl/Tempo")
    readonly property var pedalState: pedal && pedal.translator ? pedal.translator.state : undefined
    readonly property real bpm: tempo && tempo.translator ? Number(tempo.translator.unnormalized) : 0
    readonly property bool hasTempo: isFinite(bpm) && bpm > 0
    property bool beat: false
    property string mode: Setting.read(Evil)
    readonly property bool showStatus: mode !== "off"
    readonly property bool canTap: mode === "tap" && !!(tempo && tempo.translator)
    property double lastTap: 0
    property var intervals: []

    onHasTempoChanged: if (!hasTempo) status.beat = false
    onModeChanged: resetTaps()
    onVisibleChanged: {
        resetTaps();
        if (visible)
            mode = Setting.read(Evil);
    }

    function resetTaps() {
        lastTap = 0;
        intervals = [];
    }

    function tap(now) {
        if (!canTap)
            return;
        var gap = now - lastTap;
        if (!lastTap || gap > 2000 || gap < 0) {
            intervals = [];
        } else {
            if (gap < 250)
                return;
            var recent = intervals.concat([gap]).slice(-4);
            intervals = recent;
            var total = recent.reduce(function (sum, interval) { return sum + interval; }, 0);
            tempo.translator.unnormalized = Math.round(60000 * recent.length / total);
        }
        lastTap = now;
        if (pulseTimer.running)
            pulseTimer.restart();
        beat = true;
        beatOff.restart();
    }

    Timer {
        running: status.visible
        repeat: true
        interval: 250
        onTriggered: status.mode = Setting.read(Evil)
    }

    Timer {
        id: pulseTimer
        running: status.visible && status.showStatus && status.hasTempo
        repeat: true
        interval: status.hasTempo ? Math.round(60000 / status.bpm) : 1000
        onTriggered: {
            status.beat = true;
            beatOff.restart();
        }
    }

    Timer {
        id: beatOff
        interval: 85
        onTriggered: status.beat = false
    }

    Rectangle {
        anchors.fill: parent
        visible: status.showStatus
        color: "#202020"
        radius: 4

        Text {
            x: 27
            y: 1
            width: 29
            height: 12
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: "EXP"
            color: "#D2D6D2"
            font.pixelSize: 10
            font.bold: true
        }

        Text {
            x: 56
            y: -3
            width: 35
            height: 34
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: status.pedalState === true ? "B" : status.pedalState === false ? "A" : "�"
            // A amarelo, B vermelho: da para ver de longe qual pedal esta ativo
            color: status.pedalState === true ? "#FF3B30" : "#FFBF24"
            font.pixelSize: 36
            font.bold: true
        }

        Text {
            x: 3
            y: 12
            width: 53
            height: 29
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: status.hasTempo ? String(Math.round(status.bpm)) : "�"
            color: "#FFFFFF"
            font.pixelSize: 27
            font.bold: true
        }

        Text {
            x: 58
            y: 28
            width: 28
            height: 12
            verticalAlignment: Text.AlignVCenter
            text: "BPM"
            color: "#D2D6D2"
            font.pixelSize: 10
            font.bold: true
        }

        Rectangle {
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.top: parent.top
            anchors.topMargin: 3
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 3
            width: 10
            radius: 3
            color: status.beat ? "#44F511" : "#505650"
            visible: status.hasTempo
        }

        MouseArea {
            anchors.fill: parent
            enabled: status.canTap
            onClicked: status.tap(Date.now())
        }
    }
    // Aviso grande ao trocar o pedal de expressao (A amarelo, B vermelho): 1 s, sem bloquear o toque.
    // Troca de rig nao conta: qualquer mudanca perto do carregamento e ignorada. Segue a chave EXP / BPM.
    readonly property var rigId: Evil.getProperty("/Engine/PresetCtrl/Rigs/LoadedID")
    readonly property string rigAtual: rigId && rigId.translator ? String(rigId.translator.string) : ""
    property var pedalAntes: undefined
    property double rigTrocou: Date.now()
    onRigAtualChanged: { rigTrocou = Date.now(); avisoEspera.stop(); aviso.visible = false; }
    onPedalStateChanged: {
        var antes = pedalAntes;
        pedalAntes = pedalState;
        if (typeof antes !== "boolean" || typeof pedalState !== "boolean" || antes === pedalState)
            return;
        if (showStatus && visible && Date.now() - rigTrocou > 1500)
            avisoEspera.restart();
    }
    // espera curta: se o rig estiver trocando, o LoadedID chega neste intervalo e cancela
    Timer { id: avisoEspera; interval: 50; onTriggered: { aviso.letra = status.pedalState ? "B" : "A"; aviso.visible = true; avisoFim.restart(); } }
    Timer { id: avisoFim; interval: 1000; onTriggered: aviso.visible = false }
    Component.onCompleted: {
        pedalAntes = pedalState;
        // primeiro item deitado a partir da raiz: a raiz da MX5 e em pe e gira dentro dela
        var p = status, tela = null;
        while (p) { if (p.width >= 800 && p.width > p.height) tela = p; p = p.parent; }
        if (tela) aviso.parent = tela;
    }
    Rectangle {
        id: aviso
        property string letra: "A"
        readonly property color cor: letra === "B" ? "#FF3B30" : "#FFBF24"
        readonly property real k: height / 480
        anchors.fill: parent
        visible: false
        z: 9000
        color: "transparent"
        border.color: cor
        border.width: Math.round(16 * k)
        Rectangle {
            anchors.centerIn: parent
            width: Math.round(420 * aviso.k)
            height: Math.round(140 * aviso.k)
            radius: Math.round(20 * aviso.k)
            color: aviso.cor
            border.color: "#101010"
            border.width: Math.round(4 * aviso.k)
            Text {
                anchors.centerIn: parent
                text: "EXP " + aviso.letra
                color: "#101010"
                font.pixelSize: Math.round(92 * aviso.k)
                font.bold: true
            }
        }
    }
    VnDropSnap { }   // Drop: 1 clique do seletor = 1 semitom
    VnCores { }   // cor Starcz automatica ao inserir pedal (sempre carregado com o rig)
}
