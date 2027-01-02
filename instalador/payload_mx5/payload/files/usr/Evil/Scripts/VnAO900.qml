// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
import QtQuick 2.2
VnPanel {
    id: p
    fs: 1.3
    accent: "#48d7d0"
    // The host must select this component only for the single Amp lab instance.
    property var source: null
    function control(n) {
        if (source) return source[n]
        var e = Evil.getProperty("/Engine/Patch/Amp/" + n)
        return e && e.translator ? e.translator : null
    }
    function value(n) { var t=control(n); return t ? Number(t.value) : 0 }
    function write(n, x) {
        var t=control(n)
        if (t && t.editable !== false) t.value=Math.min(1,Math.max(0,x))
    }
    function knob(label,n,slot,width,eq) {
        return {kind:"knob", label:label, slot:slot, w:width,
            pos:function(){return value(n)},
            set:function(x){write(n,x)},
            text:function(){
                if (!control(n)) return "--"
                if(n==="Presence"){ var o=Math.round(p.mixO*100); return o===50 ? "50 / 50" : (o<50 ? "A "+(100-o)+"%" : "O "+o+"%"); }
                if(eq){ var d=(value(n)-0.5)*24; if(Math.abs(d)<0.05) d=0; return (d>0 ? "+" : "")+d.toFixed(1)+" dB"; }
                return Math.round(value(n)*100)+"%"
            }}
    }
    function toggle(label,n) {
        return {kind:"switch",label:label,w:1,options:["OFF","ON"],
          index:function(){return value(n)>.5 ? 1 : 0},
          pick:function(i){write(n,i)}}
    }
    // slot -1 = sem posicao na lista do Evil; o seletor fisico gira esses pelo modo virtual do VnPanel.
    rows: [
        {h:60,wsum:4,items:[knob("GAIN","GainA",1,1),knob("DRIVE","GainB",11,1),knob("MOD","Presence",8,2)]},
        {h:56,wsum:4,items:[knob("BLEND","Resonance",9,1),knob("LEVEL","Master",10,1),knob("COMP","TremDepth",-1,1),toggle("DIST","MidBoost")]},
        {h:56,wsum:4,items:[knob("80 Hz","Bass",4,1,true),knob("250 Hz","Mid",5,1,true),knob("500 Hz","Treble",6,1,true),toggle("BITE","Bright")]},
        {h:56,wsum:4,items:[knob("1.5 kHz","Level",-1,1,true),knob("3 kHz","Intensity",-1,1,true),knob("5 kHz","JCDistortion",-1,1,true),toggle("GROWL","Bottom")]}
    ]
    function omega(x){
        var curve=[0,.12,.385,.735,1],t=Math.min(4,Math.max(0,x*4)),i=Math.min(3,Math.floor(t))
        return curve[i]+(curve[i+1]-curve[i])*(t-i)
    }
    readonly property real mixO: tick>=0 ? omega(value("Presence")) : 0
    Item {
        x:290; y:17; width:272; height:60
        Repeater {
            model:2
            Text {
                x:index ? 179 : 6; y:13; width:87; height:26
                horizontalAlignment:Text.AlignHCenter; verticalAlignment:Text.AlignVCenter
                text:index ? "OMEGA" : "ALPHA"
                color: index ? (p.mixO>=.5 ? "#FACC15" : "#abaeb4") : (p.mixO<=.5 ? "#38BDF8" : "#abaeb4")
                font.pixelSize:16; font.bold:true
            }
        }
        Rectangle {
            x:10; y:48; width:252; height:6; radius:3
            color:"#48494f"
            Rectangle {x:parent.width/2-1; y:-1; width:2; height:8; color:"#939497"}
            Rectangle {x:parent.width*Math.min(.5,p.mixO); width:parent.width*Math.abs(.5-p.mixO); height:6; radius:3; color:p.mixO<=.5 ? "#38BDF8" : "#FACC15"}
            Rectangle {x:parent.width*p.mixO-3; y:-3; width:6; height:12; radius:2; color:"#fff6dc"}
        }
    }
}

