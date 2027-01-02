// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
#pragma once
#include "ao900.hpp"
#include <cstring>
namespace ao900 {
// Values from the primary Amp translator, normalized. Selection is outside audio thread.
struct EpbControls {
 float gainA,gainB,presence,resonance,master,tremDepth,bass,mid,treble,level,intensity,jcDistortion,bright,bottom;
 bool midBoost=false; // DIST, independent of Amp bypass
 bool decode(float* out) const {
  const float values[]={gainA,gainB,presence,resonance,master,tremDepth,bass,mid,treble,level,intensity,jcDistortion,bright,bottom};
  for(unsigned k=0;k<14;k++){
   unsigned bits; std::memcpy(&bits,&values[k],4);
   if((bits&0x7f800000u)==0x7f800000u || values[k]<0 || values[k]>1)return false;
   out[k]=k<12?values[k]:float(values[k]>=.5f);
  }
  if(!midBoost) out[3]=0.f; // R2 smooths blend, keep stored Resonance
  return true;
 }
};
struct EpbAdapter {
 Engine dsp;
 bool running=false;
 bool render(bool selected,const EpbControls& controls,float** in,float** out,unsigned channels,int frames){
  float params[14];
  if(!selected || channels<1 || channels>2 || frames<=0 || !controls.decode(params)){
   running=false;
   return false;
  }
  if(!running){ dsp=Engine{};running=true; }
  dsp.run(params,in,out,channels,frames);
  return true;
 }
};
inline bool labSelected(const char* rigId,const char* model,bool dual,unsigned instance){
 return rigId && model && !dual && instance==0 && !std::strcmp(rigId,"180e8f03-c02f-486b-b8a1-877b626c487e") && !std::strcmp(model,"11 EPB II Clean");
}
}

