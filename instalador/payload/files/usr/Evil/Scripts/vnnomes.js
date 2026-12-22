// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
// [v9.5] Nomes do mod no Hardware Assign (ligacao do Pedal A/B, botao de pe e lista de escolha).
// A MX5 mostra os nomes dos pedais de fabrica que o mod reaproveita; aqui eles viram os nomes das telas.
// Chaves = textos que o Evil mostra (lidos na MX5 em 29/11/2026 pelo Hardware Assign). So apresentacao:
// o Evil, o banco e o motor continuam usando os nomes nativos.
.pragma library

var M = { "8-Bit Crush": "NAM A2 PRO", "Panner": "Drop Starcz", "Smart Harm": "Synth Starcz", "Pitch Delay": "BD DI V3", "Tri Fuzz": "Bass Big Muffin", "B Dist 7000": "B Dist 7000 vX", "Anxiety OD": "Tynder", "IR": "IR STARCZ", "IR (1024)": "IR STARCZ (1024)", "Ring Mod": "NAM LITE", "Party Verb": "Starcz Verb", "AIR Delay": "Starcz Delay", "Green JRC-OD": "TS Starcz", "Graphic EQ": "Starcz CalQ", "Side Comp": "Starcz Comp", "Para EQ": "Starcz ParaEQ", "Bass EQ": "Starcz Bass EQ", "White Boost": "Boo Booster" };   // [v11.10] nomes Starcz dos 4 EQ/Comp   // [v10] nomes das capas

// [v16b] tela propria de cada pedal do mod (a tela do pedal no Evil le daqui: V.U[nome sem " 2"])
var U = { "Pitch Delay": "BddiV2", "8-Bit Crush": "VnNam", "Panner": "VnDrop", "Smart Harm": "VnSynth", "B Dist 7000": "VnBDist", "Tri Fuzz": "VnBigMuff", "Anxiety OD": "VnTynder", "Ring Mod": "VnLite", "Party Verb": "VnVerb", "AIR Delay": "VnDelay", "Green JRC-OD": "VnTS", "Graphic EQ": "VnCalQ", "Side Comp": "VnComp", "Para EQ": "VnParaEQ", "Bass EQ": "VnBassEQ", "White Boost": "VnBoo" };   // [v11.10] telas Starcz dos 4 EQ/Comp

var P = {
    "Green JRC-OD": { "Drive": "DRIVE", "Tone": "TONE", "Level": "LEVEL" },
    "8-Bit Crush": { "Drive": "INPUT", "Crush Gain": "OUTPUT", "Mix": "BLEND", "Bit Power": "BASS", "Resampling": "MODEL NAM",
                     "Res Smooth": "TREBLE", "Threshold": "GATE", "Crush Comp": "MID", "Freq": "MID FREQ", "Q": "LOW CUT" },
    "Panner": { "L/R Pan": "TCHUG", "Rate": "TIGHT", "Delay": "LEVEL", "Shape": "TIMBRE", "Depth": "DROP",
                "Intensidade": "DROP", "Intensidad": "DROP", "Intensit�": "DROP" },
    "Smart Harm": { "Mix": "EFFECT", "Voice 2 Vol": "DIRECT", "Voice Detune 1": "FREQ", "Voice Detune 2": "RES",
                    "Glide Time": "CTRL", "Voice Delay 1": "DECAY", "Voice Delay 2": "SUB" },
    "Pitch Delay": { "Delay": "N/A", "Mix": "BLEND", "Feedback": "DRIVE", "Level": "LEVEL", "Detune": "PRESENCE",
                     "Low Cut": "BASS", "High Cut": "TREBLE", "Width": "MID", "Tails": "BASS SHIFT" },
    "B Dist 7000": { "Drive": "DRIVE", "Dist Level": "LEVEL", "Blend": "BLEND", "Master": "MASTER", "Bass": "BASS",
                     "Low Mid": "LO MID", "Low Mid Freq": "LO FREQ", "High Mid": "HI MID", "High Mid Freq": "HI FREQ",
                     "Treble": "TREBLE", "Attack": "ATTACK", "Grunt": "GRUNT" },
    "Tri Fuzz": { "Sustain": "SUSTAIN", "Tone": "TONE", "Volume": "VOLUME" },
    "Anxiety OD": { "Drive": "DRIVE", "Tone": "TONE", "Level": "LEVEL", "Hi-Lo": "MODE" },
    "Ring Mod": { "Rate": "MODEL", "Mix": "IN GAIN", "Tone": "OUT GAIN" },  // [v16] NAM LITE
    "Party Verb": { "Mode": "MODE", "Time": "TIME", "Damp": "DAMP", "Width": "WIDTH", "Mix": "MIX", "Gain": "GAIN", "Tails": "TAILS" },   // [v11.3] Starcz Verb
    "AIR Delay": { "Delay": "TIME", "Sync": "SYNC", "Feedback": "FEEDBACK", "Fdbk": "FEEDBACK", "Ratio": "RATIO",
                   "FdbkHighCut": "HI CUT", "Feedback LPF": "HI CUT", "Fdbk LPF": "HI CUT", "LPF": "HI CUT",
                   "FdbkResoFreq": "MODE", "Feedback Reso Freq": "MODE", "Fdbk Res F": "MODE", "Res Frq": "MODE",
                   "FdbkReso": "DUCK", "Feedback Reso": "DUCK", "Fdbk Reso": "DUCK",
                   "LoCut": "LO CUT", "Low Cut": "LO CUT", "Highpass Freq": "LO CUT", "HP Freq": "LO CUT",
                   "Width": "WIDTH", "Mix": "MIX", "Tails": "TAILS" }   // [v11.3] Starcz Delay
};

function b(s) { return String(s).replace(/ 2$/, ""); }

// nome do pedal (mantem o " 2" da segunda copia)
// [v11.7] Pedalboard/Gig: os knobs fisicos (EncoderParamInfo) recebem o nome CURTO do pedal ("NAM PRO", "Pitch Del"...)
// e o nome abreviado do parametro ("Bit Pwr", "Rsmpl"...). K leva o nome curto ao nativo; A leva a abreviacao ao nome
// da tabela P (lidos do Evil 2.7 da Pedalboard em 20/12/2026). Sem par em A, vale a abreviacao que casar com um unico nome.
var K = { "NAM PRO": "8-Bit Crush", "NAMPRO2": "8-Bit Crush 2", "SYNTH": "Smart Harm", "Sm Hrm": "Smart Harm", "Sm Hrm 2": "Smart Harm 2",
          "NAM LT": "Ring Mod", "NAM LT 2": "Ring Mod 2", "Pitch Del": "Pitch Delay", "Pitch Dl 2": "Pitch Delay 2",
          "B Dist": "B Dist 7000", "B Dist 2": "B Dist 7000 2", "Tri Fz": "Tri Fuzz", "Tri Fz 2": "Tri Fuzz 2",
          "Anxty OD": "Anxiety OD", "Anx OD 2": "Anxiety OD 2", "Party Vb": "Party Verb", "Party V 2": "Party Verb 2",
          "AIR Del": "AIR Delay", "AIR Dl 2": "AIR Delay 2" };
var A = {
    "8-Bit Crush": { "Cr Gain": "Crush Gain", "Crush": "Crush Gain", "Bit Pwr": "Bit Power", "Pwr": "Bit Power",
                     "Rsmpl": "Resampling", "Resample": "Resampling", "Re Smth": "Res Smooth", "Smooth": "Res Smooth",
                     "Thrsh": "Threshold", "Thresh": "Threshold", "Cr Comp": "Crush Comp", "Comp": "Crush Comp" },
    "Smart Harm": { "Vc 2 Vol": "Voice 2 Vol", "Vc 2": "Voice 2 Vol", "Detune 1": "Voice Detune 1", "Vc 1 Detune": "Voice Detune 1",
                    "Vc 1": "Voice Detune 1", "Detune 2": "Voice Detune 2", "Vc 2 Detune": "Voice Detune 2", "Glide": "Glide Time",
                    "Delay 1": "Voice Delay 1", "Vc 1 Delay": "Voice Delay 1", "Delay 2": "Voice Delay 2", "Vc 2 Delay": "Voice Delay 2" },
    "B Dist 7000": { "Dist Lev": "Dist Level", "Level": "Dist Level", " Level": "Dist Level", "Lo Mid": "Low Mid", "Lo Mid F": "Low Mid Freq",
                     "Lo Mid Freq": "Low Mid Freq", "Hi Mid": "High Mid", "Hi Mid F": "High Mid Freq", "Hi Mid Freq": "High Mid Freq", "Att": "Attack" },
    "Pitch Delay": { "Lo Cut": "Low Cut", "Hi Cut": "High Cut", "Feedbck": "Feedback", "Fdbk": "Feedback" }
};
// s abrevia k: mesma primeira letra e as letras de s aparecem em ordem em k (sem espacos, sem caixa)
function ab(s, k) { s = s.toLowerCase().replace(/ /g, ""); k = k.toLowerCase().replace(/ /g, ""); if (!s.length || s[0] != k[0]) return false;
    for (var i = 0, j = 0; j < k.length && i < s.length; j++) if (s[i] == k[j]) i++; return i == s.length; }

function m(s) { s = String(s); if (K[s]) s = K[s]; var k = b(s), r = M[k]; return r ? r + s.substr(k.length) : s; }

// nome de um item mostrado depois do pedal "mo": controle do mod se houver, senao nome do pedal, senao o original
function n(mo, s) { mo = String(mo); mo = K[mo] || mo; var bm = b(mo), t = P[bm], a = A[bm]; s = String(s);
    if (!t) return m(s);
    if (t.hasOwnProperty(s)) return t[s];
    if (a && a.hasOwnProperty(s) && t.hasOwnProperty(a[s])) return t[a[s]];
    var r = null, c = 0; for (var k in t) if (ab(s, k) && t[k] !== r) { r = t[k]; c++; }
    return c == 1 ? r : m(s); }

// [v11.6] capas por arquivo: nomes em C tem capa em file:///usr/Evil/Scripts/capas/ (mesmo arquivo nos 3 aparelhos);
// o resto continua no Evil. f() = tela do rig (ActiveStomp), g() = tela de detalhe (BlockDetails).
var D = "file:///usr/Evil/Scripts/capas/";
var C = {"8-Bit Crush":1,"AIR Delay":1,"AIR Filter":1,"AIR Flanger":1,"AIR Reverb":1,"AIR Vibrato":1,"Acoust Sim":1,"Acoustic Pre":1,"Ambi Verb":1,"Amp":1,"Amp/05 Tangerine 30 Ch1":1,"Amp/05 Tangerine 30 Ch12":1,"Amp/05 Tangerine 30 Ch2":1,"Amp/05 Tangerine 30 Ch22":1,"Amp/11 EPB II Clean":1,"Amp/11 EPB II Clean2":1,"Amp/11 EPB II Crunch":1,"Amp/11 EPB II Crunch2":1,"Amp/11 EPB II Hi-Lead":1,"Amp/11 EPB II Hi-Lead2":1,"Amp/11 EPB II Lo-Lead":1,"Amp/11 EPB II Lo-Lead2":1,"Amp/17 Trace Elliot Elf":1,"Amp/17 Trace Elliot Elf2":1,"Amp/59 Deluxe Gain Mod":1,"Amp/59 Deluxe Gain Mod2":1,"Amp/59 Tweed Bass":1,"Amp/59 Tweed Bass2":1,"Amp/59 Tweed Deluxe":1,"Amp/59 Tweed Deluxe2":1,"Amp/59 Tweed Prince":1,"Amp/59 Tweed Prince2":1,"Amp/64 Black Lux Norm":1,"Amp/64 Black Lux Norm2":1,"Amp/64 Black Lux Vib":1,"Amp/64 Black Lux Vib2":1,"Amp/64 Black Vib":1,"Amp/64 Black Vib2":1,"Amp/65 Black Mini":1,"Amp/65 Black Mini2":1,"Amp/65 Black Prince":1,"Amp/65 Black Prince Rev":1,"Amp/65 Black Prince Rev2":1,"Amp/65 Black Prince2":1,"Amp/65 Black SR":1,"Amp/65 Black SR2":1,"Amp/65 J45":1,"Amp/65 J452":1,"Amp/66 AC Hi Boost":1,"Amp/66 AC Hi Boost Mod":1,"Amp/66 AC Hi Boost Mod2":1,"Amp/66 AC Hi Boost2":1,"Amp/66 Flip Bass":1,"Amp/66 Flip Bass2":1,"Amp/67 Black Duo":1,"Amp/67 Black Duo2":1,"Amp/67 Black Shimmer":1,"Amp/67 Black Shimmer2":1,"Amp/67 Plexiglas Vari":1,"Amp/67 Plexiglas Vari2":1,"Amp/68 Plexi EL84 Mod":1,"Amp/68 Plexi EL84 Mod2":1,"Amp/68 Plexiglas 50W":1,"Amp/68 Plexiglas 50W2":1,"Amp/69 Blue Line Bass":1,"Amp/69 Blue Line Bass2":1,"Amp/69 Blue Line Scoop":1,"Amp/69 Blue Line Scoop2":1,"Amp/69 Plexiglas 100W":1,"Amp/69 Plexiglas 100W2":1,"Amp/82 LEAD 800 Bright":1,"Amp/82 LEAD 800 Bright2":1,"Amp/82 Lead 800 100W":1,"Amp/82 Lead 800 100W2":1,"Amp/82 Lead 800 50W":1,"Amp/82 Lead 800 50W2":1,"Amp/82 Lead 800 Bass Mod":1,"Amp/82 Lead 800 Bass Mod2":1,"Amp/82 Lead 800 TS Mod":1,"Amp/82 Lead 800 TS Mod2":1,"Amp/83 400R":1,"Amp/83 400R2":1,"Amp/84 J-120H":1,"Amp/84 J-120H2":1,"Amp/85 M-2 Lead":1,"Amp/85 M-2 Lead Cap Mod":1,"Amp/85 M-2 Lead Cap Mod2":1,"Amp/85 M-2 Lead2":1,"Amp/89 SL-100 Clean":1,"Amp/89 SL-100 Clean2":1,"Amp/89 SL-100 Crunch":1,"Amp/89 SL-100 Crunch2":1,"Amp/89 SL-100 Drive":1,"Amp/89 SL-100 Drive2":1,"Amp/89 SL-100 Ext Range":1,"Amp/89 SL-100 Ext Range2":1,"Amp/92 Treadplate Modern":1,"Amp/92 Treadplate Modern2":1,"Amp/92 Treadplate Raw":1,"Amp/92 Treadplate Raw2":1,"Amp/92 Treadplate Vintage":1,"Amp/92 Treadplate Vintage2":1,"Amp/93 MS30":1,"Amp/93 MS302":1,"Amp/97 RB-01b Blue":1,"Amp/97 RB-01b Blue2":1,"Amp/97 RB-01b Green":1,"Amp/97 RB-01b Green2":1,"Amp/97 RB-01b Red":1,"Amp/97 RB-01b Red2":1,"Amp/99 PV51 II Clean":1,"Amp/99 PV51 II Clean2":1,"Amp/99 PV51 II Crunch":1,"Amp/99 PV51 II Crunch2":1,"Amp/99 PV51 II Lead":1,"Amp/99 PV51 II Lead2":1,"Anxiety OD":1,"Anxiety OD V2":1,"Auto Swell":1,"B Dist 7000":1,"B2 Drive":1,"BBD Delay":1,"Bass EQ":1,"Black OP":1,"Black Wah":1,"Cab":1,"Cab/1x12 Black Panel Lux":1,"Cab/1x12 Black Panel Lux2":1,"Cab/1x12 Tweed Lux":1,"Cab/1x12 Tweed Lux2":1,"Cab/1x15 Open Back":1,"Cab/1x15 Open Back2":1,"Cab/1x8 Custom":1,"Cab/1x8 Custom2":1,"Cab/2x12 AC Blue":1,"Cab/2x12 AC Blue2":1,"Cab/2x12 B30":1,"Cab/2x12 B302":1,"Cab/2x12 Black Panel Duo":1,"Cab/2x12 Black Panel Duo2":1,"Cab/2x12 Silver Cone":1,"Cab/2x12 Silver Cone2":1,"Cab/4x10 Black SR":1,"Cab/4x10 Black SR2":1,"Cab/4x10 Tweed Bass":1,"Cab/4x10 Tweed Bass2":1,"Cab/4x12 65W":1,"Cab/4x12 65W2":1,"Cab/4x12 Classic 30W":1,"Cab/4x12 Classic 30W2":1,"Cab/4x12 Green 20W":1,"Cab/4x12 Green 20W2":1,"Cab/4x12 Green 25W":1,"Cab/4x12 Green 25W2":1,"Cab/8x10 Blue Line":1,"Cab/8x10 Blue Line2":1,"Capo":1,"Chord Wham":1,"Chorus":1,"D1 Dist":1,"D250 Drive":1,"DC Distort":1,"Detune":1,"DeviceBack":1,"Dim Chorus":1,"Drop Tune":1,"Dyn Delay":1,"DynIII Comp":1,"Eleven Reverb":1,"Env Filter":1,"FX-Loop":1,"Feedback":1,"Flanger":1,"Gate":1,"Glorious Drive":1,"Graphic EQ":1,"Gray Comp":1,"Green JRC-OD":1,"Guitar Synth":1,"Harm":1,"Hold":1,"IR":1,"IR (1024)":1,"IR (1024)2":1,"IR2":1,"K Drive":1,"MX Dist":1,"Mic/Cond 414 Off Axis":1,"Mic/Cond 414 On Axis":1,"Mic/Cond 67 Off Axis":1,"Mic/Cond 67 On Axis":1,"Mic/Cond 87 Off Axis":1,"Mic/Cond 87 On Axis":1,"Mic/Dyn 12 Off Axis":1,"Mic/Dyn 12 On Axis":1,"Mic/Dyn 20 Off Axis":1,"Mic/Dyn 20 On Axis":1,"Mic/Dyn 409 Off Axis":1,"Mic/Dyn 409 On Axis":1,"Mic/Dyn 421 Off Axis":1,"Mic/Dyn 421 On Axis":1,"Mic/Dyn 57 Off Axis":1,"Mic/Dyn 57 On Axis":1,"Mic/Dyn 7 Off Axis":1,"Mic/Dyn 7 On Axis":1,"Mic/Ribbon 121 Off Axis":1,"Mic/Ribbon 121 On Axis":1,"Mix":1,"More Wah":1,"Multi Chorus":1,"Noise Filter":1,"Oct Fuzz":1,"Octaves":1,"Octaves Up":1,"Orange Phaser":1,"Other":1,"Panner":1,"Para EQ":1,"Party Verb":1,"Pitch Delay":1,"Reso Delay":1,"Reverse Delay":1,"Ring Mod":1,"Rotary":1,"Round Fuzz":1,"S1 Drive":1,"Shimmer":1,"Shine Wah":1,"Side Comp":1,"Smart Harm":1,"Spring Reverb":1,"Stereo Doubler":1,"Stone Phaser":1,"Sustain":1,"Tape Echo":1,"Ten Freq EQ":1,"Time Warp":1,"Tremolo":1,"Tri Fuzz":1,"Tron Filter":1,"Tron Phaser":1,"Twelve String":1,"Vibe Phaser":1,"Vibrato":1,"Volume":1,"Wham":1,"White Bass Wah":1,"White Boost":1};
function f(n) { return C[n] ? D + n + ".png" : "../../Pages/ModuleEditors/img/" + n + ".png"; }
function g(n) { return C[n] ? D + n + ".png" : "ModuleEditors/img/" + n + ".png"; }
function h(n) { return g(b(n)); }  // capa do pedal na tela de detalhe, sem o " 2" do fim
