// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
#pragma once
#include "sdrive4.hpp"
namespace sdrive {
// Select only on creation, before init. Crossfade and reset at host boundary.
class Candidate {
 sansamp::SansAmpV2 legacy;
 DSP channels[2];
 sansamp::Controls last{};
 bool enabled=false,first=true;
 float gain=1,delta=0,target=1;
 int remaining=0;
 static bool different(const sansamp::Controls& a,const sansamp::Controls& b){
  return a.blend!=b.blend||a.drive!=b.drive||a.bass!=b.bass||a.mid!=b.mid||
    a.treble!=b.treble||a.presence!=b.presence||a.bass_40hz!=b.bass_40hz||a.voicing!=b.voicing;
 }
 public:
 sansamp::Controls c;
 bool requestSD=false;
 void init(float fs=48000.f){
  enabled=requestSD&&fs==48000.f&&c.voicing<2;
  first=true;remaining=0;legacy.c=c;legacy.init(fs);
  for(auto& ch:channels)ch=DSP{};
 }
 void process(float* const* in,float* const* out,uint32_t nc,int32_t n){
  if(!enabled){legacy.c=c;legacy.process(in,out,nc,n);return;}
  // Only V2 500/1000, enforce re-init from host before changing engine.
  if(first||different(c,last)){
   auto p=c;p.level=.5f;for(auto& ch:channels)ch.set(p);
  }
  if(first||last.level!=c.level){
   float x=std::clamp(c.level,0.f,1.f)-.5f;
   target=std::pow(10.f,x*(x<0?48.f:36.f)/20);
   if(first)gain=target;
   remaining=first?0:240;delta=(target-gain)/240;
  }
  first=false;last=c;
  for(int i=0;i<n;i++){
   if(remaining){--remaining;gain=remaining?gain+delta:target;}
   for(unsigned j=0;j<std::min(nc,2u);j++){
    float y=channels[j].tick(in[j]?in[j][i]:0);
    if(out[j])out[j][i]=gain*y;
   }
  }
 }
};
}
