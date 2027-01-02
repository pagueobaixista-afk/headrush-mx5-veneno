// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Nomes do mod no Hardware Assign (ligacao do Pedal A/B, botao de pe e lista de escolha).
// A MX5 mostra os nomes dos pedais de fabrica que o mod reaproveita; aqui eles viram os nomes das telas.
// Chaves = textos que o Evil mostra (lidos na MX5 em 29/11/2026 pelo Hardware Assign). So apresentacao:
// o Evil, o banco e o motor continuam usando os nomes nativos.
.pragma library

var M = { "Ten Freq EQ": "Core Drive", "AIR Filter": "Heavy Dist", "Shimmer": "Chorus Pro", "Multi Chorus": "Sub Octaver", "Reso Delay": "Analog Mod", "Dyn Delay": "Funk Filter", "8-Bit Crush": "NAM A2 PRO", "Panner": "Drop Starcz", "Smart Harm": "Synth Starcz", "Pitch Delay": "BD DI V3", "Tri Fuzz": "Bass Big Muffin", "B Dist 7000": "DARK 7000", "Anxiety OD": "Tynder", "IR": "IR STARCZ", "IR (1024)": "IR STARCZ (1024)", "Ring Mod": "NAM LITE", "Party Verb": "Starcz Verb", "AIR Delay": "Starcz Delay", "Green JRC-OD": "TS Starcz", "Graphic EQ": "Starcz CalQ", "Side Comp": "Starcz Comp", "Para EQ": "Starcz ParaEQ", "Bass EQ": "Starcz Simple EQ", "White Boost": "Boo Booster", "Detune": "Starcz Vintage" };   // nomes Starcz dos 4 EQ/Comp   // nomes das capas

// tela propria de cada pedal do mod (a tela do pedal no Evil le daqui: V.U[nome sem " 2"])
var U = { "Ten Freq EQ": "VnCoreDrive", "AIR Filter": "VnHeavy", "Shimmer": "VnChorusPro", "Multi Chorus": "VnSubOct", "Reso Delay": "VnAnalogMod", "Dyn Delay": "VnFunk", "Pitch Delay": "Bdv3V2", "8-Bit Crush": "VnNam", "Panner": "VnDrop", "Smart Harm": "VnSynth", "B Dist 7000": "VnBDist", "Tri Fuzz": "VnBigMuff", "Anxiety OD": "VnTynder", "Ring Mod": "VnLite", "Party Verb": "VnVerb", "AIR Delay": "VnDelay", "Green JRC-OD": "VnTS", "Graphic EQ": "VnCalQ", "Side Comp": "VnComp", "Para EQ": "VnParaEQ", "Bass EQ": "VnBassEQ", "White Boost": "VnBoo", "Detune": "VnVintage" };   // telas Starcz dos 4 EQ/Comp

var P = {"Ten Freq EQ": {"4k Gain": "MODE", "Gain4k": "MODE", "1k Gain": "GATE", "Gain1k": "GATE", "30 Gain": "DRIVE", "Gain31": "DRIVE", "60 Gain": "BLEND", "Gain62": "BLEND", "125 Gain": "TONE", "Gain125": "TONE", "2k Gain": "VOLUME", "Gain2k": "VOLUME", "250 Gain": "ATTACK", "Gain250": "ATTACK", "500 Gain": "BRIGHT", "Gain500": "BRIGHT"}, "AIR Filter": {"Mode": "MODE", "LFO Rate": "VOLUME", "LFORate": "VOLUME", "Fatness": "DRIVE", "Fat": "DRIVE", "Mix": "BLEND", "Frequency": "FILTER", "Freq": "FILTER", "Resonance": "CLIP", "Reso": "CLIP", "LFO Depth": "LOW", "LFODepth": "LOW", "Gain": "HIGH"}, "Shimmer": {"Interval": "MODE", "Reverb Time": "RATE", "ReverbTime": "RATE", "Tone": "DEPTH", "High Cut": "TONE", "HighCut": "TONE", "Mix": "MIX", "Pre-Del": "CLEAN LOW", "Delay": "CLEAN LOW", "Width": "WIDTH"}, "Multi Chorus": {"LFO Shape": "MODE", "LFOShape": "MODE", "Voices": "LOW CUT", "Mix": "CLEAN", "Depth": "OCT -1", "Pre Delay": "OCT -2", "PreDelay": "OCT -2", "Rate": "VOLUME", "Low Cut": "TONE", "LoCut": "TONE", "Width": "DIRT"}, "Reso Delay": {"Range": "MODE", "Trigger Sens": "RATE", "Threshold": "RATE", "Feedback": "DEPTH", "LPFreq": "FEEDBACK", "Mix": "MIX", "Width": "STEREO", "Attack": "CLEAN LOW"}, "Dyn Delay": {"Env 2 Mix": "MODE", "EnvMix": "MODE", "Feedback": "SENS", "Ratio": "PEAK", "Mix": "MIX", "Width": "VOLUME", "Low Cut": "BASE", "LoCut": "BASE", "High Cut": "RANGE", "HiCut": "RANGE", "Env Rate": "DECAY", "EnvRate": "DECAY", "Env 2 Fdbk": "DRIVE", "EnvFbk": "DRIVE"}, 
    "Green JRC-OD": { "Drive": "DRIVE", "Tone": "TONE", "Level": "LEVEL" },
    "8-Bit Crush": { "Drive": "INPUT", "Crush Gain": "OUTPUT", "Mix": "BLEND", "Bit Power": "BASS", "Resampling": "MODEL NAM",
                     "Res Smooth": "TREBLE", "Threshold": "GATE", "Crush Comp": "MID", "Freq": "MID FREQ", "Q": "LOW CUT" },
    "Panner": { "L/R Pan": "TCHUG", "Rate": "TIGHT", "Delay": "LEVEL", "Shape": "TIMBRE", "Depth": "DROP",
                "Intensidade": "DROP", "Intensidad": "DROP", "Intensitï¿½": "DROP" },
    "Smart Harm": { "Mix": "EFFECT", "Voice 2 Vol": "DIRECT", "Voice Detune 1": "FREQ", "Voice Detune 2": "RES",
                    "Glide Time": "CTRL", "Voice Delay 1": "DECAY", "Voice Delay 2": "SUB" },
    "Pitch Delay": { "Delay": "N/A", "Mix": "BLEND", "Feedback": "DRIVE", "Level": "LEVEL", "Detune": "PRESENCE",
                     "Low Cut": "BASS", "High Cut": "TREBLE", "Width": "MID", "Tails": "BASS SHIFT" },
    "B Dist 7000": { "Drive": "DRIVE", "Dist Level": "LEVEL", "Blend": "BLEND", "Master": "MASTER", "Bass": "BASS",
                     "Low Mid": "LO MID", "Low Mid Freq": "LO FREQ", "High Mid": "HI MID", "High Mid Freq": "HI FREQ",
                     "Treble": "TREBLE", "Attack": "ATTACK", "Grunt": "GRUNT" },
    "Tri Fuzz": { "Sustain": "SUSTAIN", "Tone": "TONE", "Volume": "VOLUME" },
    "Anxiety OD": { "Drive": "DRIVE", "Tone": "TONE", "Level": "LEVEL", "Hi-Lo": "MODE" },
    "Ring Mod": { "Rate": "MODEL", "Mix": "INPUT", "Tone": "OUTPUT" },
    "Side Comp": { "Threshold": "THRESH", "Ratio": "RATIO", "Attack": "ATTACK", "Release": "RELEASE", "Knee": "TYPE / KNEE", "Gain": "GAIN" },
    "Party Verb": { "Mode": "MODE", "Time": "TIME", "Damp": "DAMP", "Width": "WIDTH", "Mix": "MIX", "Gain": "GAIN", "Tails": "TAILS" },   // Starcz Verb
    "AIR Delay": { "Delay": "TIME", "Sync": "SYNC", "Feedback": "FEEDBACK", "Fdbk": "FEEDBACK", "Ratio": "RATIO",
                   "FdbkHighCut": "HI CUT", "Feedback LPF": "HI CUT", "Fdbk LPF": "HI CUT", "LPF": "HI CUT",
                   "FdbkResoFreq": "MODE", "Feedback Reso Freq": "MODE", "Fdbk Res F": "MODE", "Res Frq": "MODE",
                   "FdbkReso": "DUCK", "Feedback Reso": "DUCK", "Fdbk Reso": "DUCK",
                   "LoCut": "LO CUT", "Low Cut": "LO CUT", "Highpass Freq": "LO CUT", "HP Freq": "LO CUT",
                   "Width": "WIDTH", "Mix": "MIX", "Tails": "TAILS" }   // Starcz Delay
};

function b(s) { return String(s).replace(/ 2$/, ""); }

// nome do pedal (mantem o " 2" da segunda copia)
// Pedalboard/Gig: os knobs fisicos (EncoderParamInfo) recebem o nome CURTO do pedal ("NAM PRO", "Pitch Del"...)
// e o nome abreviado do parametro ("Bit Pwr", "Rsmpl"...). K leva o nome curto ao nativo; A leva a abreviacao ao nome
// da tabela P (lidos do Evil 2.7 da Pedalboard em 20/12/2026). Sem par em A, vale a abreviacao que casar com um unico nome.
var K = { "10 Fr EQ": "Ten Freq EQ", "10F EQ 2": "Ten Freq EQ 2", "Filter": "AIR Filter", "Filter 2": "AIR Filter 2", "Shimmr 2": "Shimmer 2", "Multi-C": "Multi Chorus", "Mult-C 2": "Multi Chorus 2", "Reso Del": "Reso Delay", "Reso Dl 2": "Reso Delay 2", "Dyn Del": "Dyn Delay", "Dyn Dl 2": "Dyn Delay 2", "Graph EQ": "Graphic EQ", "Grp EQ 2": "Graphic EQ 2", "Par EQ": "Para EQ", "Par EQ 2": "Para EQ 2", "Sd Comp": "Side Comp", "Sd Comp 2": "Side Comp 2", "Bss EQ": "Bass EQ", "Bss EQ 2": "Bass EQ 2", "W-Boost": "White Boost", "W-Bst 2": "White Boost 2", "JRC-OD": "Green JRC-OD", "JRC 2": "Green JRC-OD 2", "NAM PRO": "8-Bit Crush", "NAMPRO2": "8-Bit Crush 2", "SYNTH": "Smart Harm", "Sm Hrm": "Smart Harm", "Sm Hrm 2": "Smart Harm 2",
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

// nome no botao de pe (FootSwitchInfoField): o Evil manda o nome curto ("JRC-OD", "Graph EQ") ou o inteiro; os dois viram o nome Starcz curto.
var FS = { "TEN FREQ EQ": "CORE", "AIR FILTER": "HEAVY", "SHIMMER": "CHORUS PRO", "MULTI CHORUS": "SUB OCT", "RESO DELAY": "ANALOG", "DYN DELAY": "FUNK", "10 FR EQ": "CORE", "10F EQ": "CORE", "FILTER": "HEAVY", "SHIMMR": "CHORUS PRO", "MULTI-C": "SUB OCT", "MULT-C": "SUB OCT", "RESO DEL": "ANALOG", "RESO DL": "ANALOG", "DYN DEL": "FUNK", "DYN DL": "FUNK", "8-BIT CRUSH": "NAM PRO", "NAM PRO": "NAM PRO", "NAMPRO": "NAM PRO", "RING MOD": "NAM LITE", "NAM LT": "NAM LITE",
           "PANNER": "DROP", "SMART HARM": "SYNTH", "SYNTH": "SYNTH", "SM HRM": "SYNTH", "PITCH DELAY": "BD DI", "PITCH DEL": "BD DI", "PITCH DL": "BD DI",
           "TRI FUZZ": "BIG MUFFIN", "TRI FZ": "BIG MUFFIN", "B DIST 7000": "DARK 7000", "B DIST": "DARK 7000", "DARK": "DARK 7000",
           "ANXIETY OD": "TYNDER", "ANXTY OD": "TYNDER", "ANX OD": "TYNDER", "GREEN JRC-OD": "TS STARCZ", "JRC-OD": "TS STARCZ", "JRC": "TS STARCZ",
           "WHITE BOOST": "BOO", "W-BOOST": "BOO", "W-BST": "BOO", "BOO": "BOO", "GRAPHIC EQ": "CALQ", "GRAPH EQ": "CALQ", "GRP EQ": "CALQ",
           "SIDE COMP": "ST COMP", "SD COMP": "ST COMP", "PARA EQ": "PARAEQ", "PAR EQ": "PARAEQ", "BASS EQ": "SIMPLE EQ", "BSS EQ": "SIMPLE EQ",
           "PARTY VERB": "ST VERB", "PARTY VB": "ST VERB", "PARTY V": "ST VERB", "AIR DELAY": "ST DELAY", "AIR DEL": "ST DELAY", "AIR DL": "ST DELAY",
           "DETUNE": "VINTAGE" };
function fsn(t) { t = String(t); var u = t.toUpperCase(), d = / ?2$/.test(u) && !FS.hasOwnProperty(u), k = d ? u.replace(/ ?2$/, "") : u;
    return FS.hasOwnProperty(k) ? FS[k] + (d ? " 2" : "") : t; }

// capas por arquivo: nomes em C tem capa em file:///usr/Evil/Scripts/capas/ (mesmo arquivo nos 3 aparelhos);
// o resto continua no Evil. f() = tela do rig (ActiveStomp), g() = tela de detalhe (BlockDetails).
var D = "file:///usr/Evil/Scripts/capas/";
var C = {"8-Bit Crush":1,"AIR Delay":1,"AIR Filter":1,"AIR Flanger":1,"AIR Reverb":1,"AIR Vibrato":1,"Acoust Sim":1,"Acoustic Pre":1,"Ambi Verb":1,"Amp":1,"Amp/05 Tangerine 30 Ch1":1,"Amp/05 Tangerine 30 Ch12":1,"Amp/05 Tangerine 30 Ch2":1,"Amp/05 Tangerine 30 Ch22":1,"Amp/11 EPB II Clean":1,"Amp/11 EPB II Clean2":1,"Amp/11 EPB II Crunch":1,"Amp/11 EPB II Crunch2":1,"Amp/11 EPB II Hi-Lead":1,"Amp/11 EPB II Hi-Lead2":1,"Amp/11 EPB II Lo-Lead":1,"Amp/11 EPB II Lo-Lead2":1,"Amp/17 Elf":1,"Amp/17 Elf2":1,"Amp/59 Deluxe Gain Mod":1,"Amp/59 Deluxe Gain Mod2":1,"Amp/59 Tweed Bass":1,"Amp/59 Tweed Bass2":1,"Amp/59 Tweed Deluxe":1,"Amp/59 Tweed Deluxe2":1,"Amp/59 Tweed Prince":1,"Amp/59 Tweed Prince2":1,"Amp/64 Black Lux Norm":1,"Amp/64 Black Lux Norm2":1,"Amp/64 Black Lux Vib":1,"Amp/64 Black Lux Vib2":1,"Amp/64 Black Vib":1,"Amp/64 Black Vib2":1,"Amp/65 Black Mini":1,"Amp/65 Black Mini2":1,"Amp/65 Black Prince":1,"Amp/65 Black Prince Rev":1,"Amp/65 Black Prince Rev2":1,"Amp/65 Black Prince2":1,"Amp/65 Black SR":1,"Amp/65 Black SR2":1,"Amp/65 J45":1,"Amp/65 J452":1,"Amp/66 AC Hi Boost":1,"Amp/66 AC Hi Boost Mod":1,"Amp/66 AC Hi Boost Mod2":1,"Amp/66 AC Hi Boost2":1,"Amp/66 Flip Bass":1,"Amp/66 Flip Bass2":1,"Amp/67 Black Duo":1,"Amp/67 Black Duo2":1,"Amp/67 Black Shimmer":1,"Amp/67 Black Shimmer2":1,"Amp/67 Plexiglas Vari":1,"Amp/67 Plexiglas Vari2":1,"Amp/68 Plexi EL84 Mod":1,"Amp/68 Plexi EL84 Mod2":1,"Amp/68 Plexiglas 50W":1,"Amp/68 Plexiglas 50W2":1,"Amp/69 Blue Line Bass":1,"Amp/69 Blue Line Bass2":1,"Amp/69 Blue Line Scoop":1,"Amp/69 Blue Line Scoop2":1,"Amp/69 Plexiglas 100W":1,"Amp/69 Plexiglas 100W2":1,"Amp/82 LEAD 800 Bright":1,"Amp/82 LEAD 800 Bright2":1,"Amp/82 Lead 800 100W":1,"Amp/82 Lead 800 100W2":1,"Amp/82 Lead 800 50W":1,"Amp/82 Lead 800 50W2":1,"Amp/82 Lead 800 Bass Mod":1,"Amp/82 Lead 800 Bass Mod2":1,"Amp/82 Lead 800 TS Mod":1,"Amp/82 Lead 800 TS Mod2":1,"Amp/83 400R":1,"Amp/83 400R2":1,"Amp/84 J-120H":1,"Amp/84 J-120H2":1,"Amp/85 M-2 Lead":1,"Amp/85 M-2 Lead Cap Mod":1,"Amp/85 M-2 Lead Cap Mod2":1,"Amp/85 M-2 Lead2":1,"Amp/89 SL-100 Clean":1,"Amp/89 SL-100 Clean2":1,"Amp/89 SL-100 Crunch":1,"Amp/89 SL-100 Crunch2":1,"Amp/89 SL-100 Drive":1,"Amp/89 SL-100 Drive2":1,"Amp/89 SL-100 Ext Range":1,"Amp/89 SL-100 Ext Range2":1,"Amp/92 Treadplate Modern":1,"Amp/92 Treadplate Modern2":1,"Amp/92 Treadplate Raw":1,"Amp/92 Treadplate Raw2":1,"Amp/92 Treadplate Vintage":1,"Amp/92 Treadplate Vintage2":1,"Amp/93 MS30":1,"Amp/93 MS302":1,"Amp/97 RB-01b Blue":1,"Amp/97 RB-01b Blue2":1,"Amp/97 RB-01b Green":1,"Amp/97 RB-01b Green2":1,"Amp/97 RB-01b Red":1,"Amp/97 RB-01b Red2":1,"Amp/99 PV51 II Clean":1,"Amp/99 PV51 II Clean2":1,"Amp/99 PV51 II Crunch":1,"Amp/99 PV51 II Crunch2":1,"Amp/99 PV51 II Lead":1,"Amp/99 PV51 II Lead2":1,"Anxiety OD":1,"Anxiety OD V2":1,"Auto Swell":1,"B Dist 7000":1,"B2 Drive":1,"BBD Delay":1,"Bass EQ":1,"Black OP":1,"Black Wah":1,"Cab":1,"Cab/1x12 Black Panel Lux":1,"Cab/1x12 Black Panel Lux2":1,"Cab/1x12 Tweed Lux":1,"Cab/1x12 Tweed Lux2":1,"Cab/1x15 Open Back":1,"Cab/1x15 Open Back2":1,"Cab/1x8 Custom":1,"Cab/1x8 Custom2":1,"Cab/2x12 AC Blue":1,"Cab/2x12 AC Blue2":1,"Cab/2x12 B30":1,"Cab/2x12 B302":1,"Cab/2x12 Black Panel Duo":1,"Cab/2x12 Black Panel Duo2":1,"Cab/2x12 Silver Cone":1,"Cab/2x12 Silver Cone2":1,"Cab/4x10 Black SR":1,"Cab/4x10 Black SR2":1,"Cab/4x10 Tweed Bass":1,"Cab/4x10 Tweed Bass2":1,"Cab/4x12 65W":1,"Cab/4x12 65W2":1,"Cab/4x12 Classic 30W":1,"Cab/4x12 Classic 30W2":1,"Cab/4x12 Green 20W":1,"Cab/4x12 Green 20W2":1,"Cab/4x12 Green 25W":1,"Cab/4x12 Green 25W2":1,"Cab/8x10 Blue Line":1,"Cab/8x10 Blue Line2":1,"Capo":1,"Chord Wham":1,"Chorus":1,"D1 Dist":1,"D250 Drive":1,"DC Distort":1,"Detune":1,"DeviceBack":1,"Dim Chorus":1,"Drop Tune":1,"Dyn Delay":1,"DynIII Comp":1,"Eleven Reverb":1,"Env Filter":1,"FX-Loop":1,"Feedback":1,"Flanger":1,"Gate":1,"Glorious Drive":1,"Graphic EQ":1,"Gray Comp":1,"Green JRC-OD":1,"Guitar Synth":1,"Harm":1,"Hold":1,"IR":1,"IR (1024)":1,"IR (1024)2":1,"IR2":1,"K Drive":1,"MX Dist":1,"Mic/Cond 414 Off Axis":1,"Mic/Cond 414 On Axis":1,"Mic/Cond 67 Off Axis":1,"Mic/Cond 67 On Axis":1,"Mic/Cond 87 Off Axis":1,"Mic/Cond 87 On Axis":1,"Mic/Dyn 12 Off Axis":1,"Mic/Dyn 12 On Axis":1,"Mic/Dyn 20 Off Axis":1,"Mic/Dyn 20 On Axis":1,"Mic/Dyn 409 Off Axis":1,"Mic/Dyn 409 On Axis":1,"Mic/Dyn 421 Off Axis":1,"Mic/Dyn 421 On Axis":1,"Mic/Dyn 57 Off Axis":1,"Mic/Dyn 57 On Axis":1,"Mic/Dyn 7 Off Axis":1,"Mic/Dyn 7 On Axis":1,"Mic/Ribbon 121 Off Axis":1,"Mic/Ribbon 121 On Axis":1,"Mix":1,"More Wah":1,"Multi Chorus":1,"Noise Filter":1,"Oct Fuzz":1,"Octaves":1,"Octaves Up":1,"Orange Phaser":1,"Other":1,"Panner":1,"Para EQ":1,"Party Verb":1,"Pitch Delay":1,"Reso Delay":1,"Reverse Delay":1,"Ring Mod":1,"Rotary":1,"Round Fuzz":1,"S1 Drive":1,"Shimmer":1,"Shine Wah":1,"Side Comp":1,"Smart Harm":1,"Spring Reverb":1,"Stereo Doubler":1,"Stone Phaser":1,"Sustain":1,"Tape Echo":1,"Ten Freq EQ":1,"Time Warp":1,"Tremolo":1,"Tri Fuzz":1,"Tron Filter":1,"Tron Phaser":1,"Twelve String":1,"Vibe Phaser":1,"Vibrato":1,"Volume":1,"Wham":1,"White Bass Wah":1,"White Boost":1};
function e(n) { return String(n).replace(/^(Amp\/17 )Tr.*(Elf2?)$/, "$1$2"); }   // nome curto da capa
function f(n) { var o = n; n = e(n); return C[n] ? D + n + ".png" : "../../Pages/ModuleEditors/img/" + o + ".png"; }
function g(n) { var o = n; n = e(n); return C[n] ? D + n + ".png" : "ModuleEditors/img/" + o + ".png"; }
function h(n) { return g(b(n)); }  // capa do pedal na tela de detalhe, sem o " 2" do fim

function aoLab(e){
 function ctl(s){var p=e.getProperty("/Engine/"+s);return p && p.translator}
 var freq=ctl("Patch/Amp/MidFreq"),rate=ctl("Patch/Amp/TremSpeed"),kind=ctl("Patch/Amp/Type"),dual=ctl("Patch/Amp/Doubling")
 return freq && rate && Number(freq.unnormalized)==2277 && Math.abs(Number(rate.unnormalized)-3.73)<0.001 && kind && kind.index==46 && dual && !dual.state
}

function ampArt(e,n,chain){
 if(String(n)=="11 EPB II Clean" && aoLab(e)) return D+"Amp/AO900LAB.png"
 return chain ? f("Amp/"+n) : g("Amp/"+n)
}
function bm(e,s){ return b(s)==="Amp" && aoLab(e) ? "AO900" : m(b(s)); }

// encoders fisicos (Pedalboard e Gigboard). Na edicao do bloco o Evil manda o nome do PARAMETRO em duas linhas ("Fdbk" + "Res Frq"),
// sem dizer o pedal: o pedal vem do bloco aberto. eh = linha de cima, el = nome, ev = valor, eu = unidade.
var E = {"AIR Delay": {"Delay": ["TIME"], "Fdbk": ["FEEDBACK"], "Fdbk LPF": ["HI CUT"], "Fdbk Res Frq": ["MODE", "D"], "Fdbk Reso": ["DUCK"], "HP Freq": ["LO CUT"]}, "Panner": {"L/R Pan": ["TCHUG", "%"], "Rate": ["TIGHT", "%"], "Delay": ["LEVEL", "L"], "Sqr/Tri Shape": ["TIMBRE"], "Depth": ["DROP", "S"], "Sync": ["MIX", ["100%", "+CLEAN"]]}, "8-Bit Crush": {"Drive": ["INPUT", "L"], "Crush Gain": ["OUTPUT", "L"], "Mix": ["BLEND"], "Bit Mode": ["MODE", ["AUTO", "FULL", "FULL", "LITE", "AUTO", "FULL", "AUTO", "LITE", "AUTO", "AUTO", "AUTO", "AUTO"]], "Bit Pwr": ["BASS", "L"], "Rsmpl": ["MODEL", "N"], "Rsmpl Smooth": ["TREBLE", "L"], "Thrsh": ["GATE", "G"], "Crush Comp": ["MID", "L"], "Freq": ["MID FREQ"], "Q": ["LOW CUT", "Q"]}, "Ring Mod": {"Freq": ["MODEL", "R"], "Mix": ["INPUT", "L"], "Tone": ["OUTPUT", "L"]}, "Smart Harm": {"Mix": ["EFFECT"], "Vc 2 Vol": ["DIRECT"], "Vc 1 Detune": ["FREQ"], "Vc 2 Detune": ["RES"], "Glide Time": ["CTRL", "%"], "Vc 1 Delay": ["DECAY"], "Vc 2 Delay": ["SUB"]}, "Pitch Delay": {"Delay": ["N/A", "-"], "Mix": ["BLEND"], "Fdbk": ["DRIVE", "%"], "Level": ["LEVEL", "V"], "Detune": ["PRESENCE", "%"], "Low Cut": ["BASS", "B"], "High Cut": ["TREBLE", "T"], "Width": ["MID", "L"], "Tails": ["BASS SHIFT"]}, "B Dist 7000": {"Dist Level": ["LEVEL"], "Mast": ["MASTER"], "Low Mid": ["LO MID"], "Lo Mid Freq": ["LO FREQ"], "High Mid": ["HI MID"], "Hi Mid Freq": ["HI FREQ"], "Att": ["ATTACK"]}, "Tri Fuzz": {"Vol": ["VOLUME"], "Sus": ["SUSTAIN"]}, "Anxiety OD": {"Lo-Hi": ["MODE"]}, "White Boost": {"Treb": ["TREBLE"]}, "Detune": {"Mix": ["BLEND"], "Detune 1": ["DRIVE", "%"], "Detune 2": ["MASTER", "%"], "Voices": ["DIST", ["OFF", "ON"]], "Level": ["TREBLE", "%"], "Width": ["LEVEL"], "Delay 1": ["SWITCHES"], "Delay 2": ["LOW MIDS", "%"], "Low Cut": ["BASS", "%"], "High Cut": ["HIGH MIDS", "%"]}, "Ten Freq EQ": {"4k": ["MODE", ["SMOOTH", "KING", "TIGHT"]], "1k": ["GATE", "%"], "30": ["DRIVE", "%"], "60": ["BLEND", "%"], "125": ["TONE", "%"], "2k": ["VOLUME", "%"], "250": ["ATTACK", "%"], "500": ["BRIGHT", "%"], "8k": ["N/A", "-"], "16k": ["N/A", "-"], "Gain": ["N/A", "-"]}, "AIR Filter": {"Mode": ["MODE", ["RAT", "STACK", "SAW"]], "LFO Rate": ["VOLUME", "%"], "Fat": ["DRIVE", "%"], "Mix": ["BLEND", "%"], "Freq": ["FILTER", "%"], "Reso": ["CLIP", "%"], "LFO Depth": ["LOW", "%"], "Gain": ["HIGH", "%"], "LFO Sync": ["N/A", "-"]}, "Shimmer": {"Interv": ["MODE", ["70s", "STUDIO", "TRI 80", "BASS"]], "Rev Time": ["RATE", "%"], "Tone": ["DEPTH", "%"], "High Cut": ["TONE", "%"], "Mix": ["MIX", "%"], "Pre Delay": ["CLEAN LOW", "%"], "Width": ["WIDTH", "%"], "Sync": ["N/A", "-"], "Tails": ["N/A", "-"]}, "Multi Chorus": {"LFO Shape": ["MODE", ["CLASSIC", "SYNTH"]], "Voices": ["LOW CUT", ["26 Hz", "34 Hz", "60 Hz"]], "Mix": ["CLEAN", "%"], "Depth": ["OCT -1", "%"], "Pre Delay": ["OCT -2", "%"], "Rate": ["VOLUME", "%"], "Lo Cut": ["TONE", "%"], "Width": ["DIRT", "%"], "Sync": ["N/A", "-"]}, "Reso Delay": {"Range": ["MODE", ["PHASER", "VIBE", "FLANGER", "TREMOLO"]], "Trig Sense": ["RATE", "%"], "Feedback": ["DEPTH", "%"], "LPFreq": ["FEEDBACK", "%"], "Mix": ["MIX", "%"], "Width": ["STEREO", "%"], "Attack": ["CLEAN LOW", "%"], "Tails": ["N/A", "-"]}, "Dyn Delay": {"Env Mix": ["MODE", ["OPEN LOW", "OPEN MID", "CLOSE"]], "Fdbk": ["SENS", "%"], "Ratio": ["PEAK", "%"], "Mix": ["MIX", "%"], "Width": ["VOLUME", "%"], "Low Cut": ["BASE", "%"], "High Cut": ["RANGE", "%"], "Env Rate": ["DECAY", "%"], "Env Fdbk": ["DRIVE", "%"], "Delay": ["N/A", "-"], "Sync": ["N/A", "-"], "Stereo": ["N/A", "-"], "Tails": ["N/A", "-"]}};
function _tr(e, s) { var p = e.getProperty(s); return p && p.translator ? p.translator : null; }
function cur(e) { var c = _tr(e, "/Engine/RedirCtrl/CurModule"), t = c ? _tr(e, "/Engine/Patch/Chain/ModuleType" + c.index) : null; return t ? String(t.string) : ""; }
function en(e, h, l) { h = String(h); l = String(l); var t = E[b(cur(e))], k = (h + " " + l).replace(/ +/g, " ").replace(/^ | $/g, ""); return t && t.hasOwnProperty(k) ? t[k] : null; }
function eh(e, h, l) { return en(e, h, l) || !String(l).length ? "" : m(h); }
function el(e, h, l) { var r = en(e, h, l); return r ? r[0] : String(l).length ? n(h, l) : String(h); }
var DHZ = [130, 230, 400, 680, 1080, 1980, 3550, 6600, 9600], DN = ["CLEAN", "PING", "TAPE", "BBD", "DUAL", "TAPS", "REVERSE", "DIFF", "LEGACY"];
function ev(e, h, l, t) { if (!t) return ""; var r = en(e, h, l), f = r ? r[1] : null, x = Number(t.value); if (!f) return String(t.stringNoUnits);
    if (f === "-") return ""; if (f === "%") return String(Math.round(100 * x));
    if (f === "S") { var i = Math.max(0, Math.min(23, Math.round(x * 23))); return i < 12 ? String(i - 12) : "+" + (i - 11); }
    if (f === "B") { x = Math.log(1 + 24 * x) / Math.log(25); f = "L"; } if (f === "T") { x = Math.log(1 + 39 * x) / Math.log(40); f = "L"; }   // BD DI: mesma curva da tela
    if (f === "L" || f === "V") { var d = Math.round(10 * (f === "L" ? (x - 0.5) * 24 : x <= 10 / 11 ? 26.4 * x - 24 : 132 * (x - 10 / 11))) / 10; return (d > 0 ? "+" : "") + (d === 0 ? 0 : d).toFixed(1); }
    if (f === "N") return "#" + Math.max(0, Math.round((1 / 300 + x * (1 - 1 / 300)) * 1000) - 3); if (f === "R") return "#" + Math.round(1800 * x);   // numero do modelo NAM (PRO e LITE)
    if (f === "G") return x <= 1 / 60 ? "OFF" : String(Math.round(60 * x - 90)); if (f === "Q") return x < 0.02 ? "OFF" : String(Math.round(20 * Math.pow(6, (x - 0.02) / 0.98)));
    if (f === "D") { var q = 0; for (var j = 1; j < 9; j++) if (Math.abs(x - Math.sqrt((DHZ[j] - 100) / 9900)) < Math.abs(x - Math.sqrt((DHZ[q] - 100) / 9900))) q = j; return DN[q]; }
    var k = t.numEntries !== undefined || t.index !== undefined ? t.index : Math.floor(x * f.length); return f[Math.max(0, Math.min(f.length - 1, k))]; }
function eu(e, h, l, t) { if (!t) return ""; var r = en(e, h, l), f = r ? r[1] : null; return !f ? String(t.stringUnits) : f === "%" ? "%" : f === "S" ? "semit" : f === "L" || f === "V" || f === "B" || f === "T" ? "dB" : f === "G" ? (Number(t.value) <= 1 / 60 ? "" : "dB") : f === "Q" ? (Number(t.value) < 0.02 ? "" : "Hz") : ""; }
