// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
#pragma once
#include "bdrive4.hpp"
namespace bdrive {
// Select only on creation, before init. Crossfade and reset at host boundary.
class Candidate {
 spreamp::SPreampV2 legacy;
 DSP channels[2];
 spreamp::Controls last{};
 bool enabled=false,first=true;
 float gain=1,start_gain=1,target=1;
 int remaining=0;
 static bool different(const spreamp::Controls& a,const spreamp::Controls& b){
  return a.blend!=b.blend||a.drive!=b.drive||a.bass!=b.bass||a.mid!=b.mid||
    a.treble!=b.treble||a.presence!=b.presence||a.bass_40hz!=b.bass_40hz||a.voicing!=b.voicing;
 }
 public:
 spreamp::Controls c;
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
   start_gain=gain;
   remaining=first?0:960;
  }
  first=false;last=c;
  for(int i=0;i<n;i++){
   if(remaining){
    --remaining;
    if(!remaining)gain=target;
    else{float t=1.f-remaining*(1.f/960.f),s=t*t*(3.f-2.f*t);gain=start_gain+s*(target-start_gain);}
   }
   for(unsigned j=0;j<std::min(nc,2u);j++){
    float y=channels[j].tick(in[j]?in[j][i]:0);
    if(out[j])out[j][i]=gain*y;
   }
  }
 }
};
}
