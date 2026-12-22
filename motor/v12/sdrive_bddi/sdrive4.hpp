// MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
// Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
// Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
#pragma once
#include "sansamp_v2.h"
#ifdef R1
#include "weights_d.hpp"
#else
#include "weights_r.hpp"
#endif
#include <cmath>
#include <algorithm>
namespace sdrive {
// 48 kHz mono. One instance per channel. Call set on audio thread at block boundary.
struct Filter {
 float a=0,b=0;
 float tick(float x,const float* h){
  float y=h[0]*x+a;
  a=h[1]*x-h[3]*y+b;b=h[2]*x-h[4]*y;
  return y;
 }
};
struct Bank {
 float a[18]={},b[18]={},delay[3]={};
 float tick(float x,const float* h,float* dry=nullptr){
  float v=h[0]*x,d=0;const float* clean=dry?h+44:h; if(dry)d=clean[0]*x;
  for(int j=2;j>=0;--j){
   v+=h[j+1]*delay[j];if(dry)d+=clean[j+1]*delay[j];
   delay[j]=j?delay[j-1]:x;
  }
  for(int j=0;j<18;++j){
   const auto c=bank[j]; float u=c[0]*x,y=u+a[j];
   a[j]=b[j]-c[1]*y;b[j]=-u-c[2]*y;
   v+=h[j+4]*y;if(dry)d+=clean[j+4]*y;
  }
  if(dry)*dry=d;
  return v;
 }
};
struct DSP {
 Bank pre,post;

 float up[9]={},down[36]={},xd[8]={},dd[8]={};
 static float sat(float x){
  x=std::clamp(x,-4.f,4.f);float a=x*x;
  return x*(135135+a*(17325+a*(378+a)))/(135135+a*(62370+a*(3150+28*a)));
 }
 float clip(float u,float bias){
  static constexpr float h[33]={-1.1775507551e-04f,-3.1900687108e-04f,-2.2541557276e-04f,7.4934102146e-04f,2.7909029694e-03f,4.8781740558e-03f,4.5874402876e-03f,-7.2977591665e-04f,-1.1495085564e-02f,-2.3550362227e-02f,-2.7957511166e-02f,-1.4230026101e-02f,2.3851233684e-02f,8.2883945671e-02f,1.4857536690e-01f,2.0032140069e-01f,2.1997426643e-01f,2.0032140069e-01f,1.4857536690e-01f,8.2883945671e-02f,2.3851233684e-02f,-1.4230026101e-02f,-2.7957511166e-02f,-2.3550362227e-02f,-1.1495085564e-02f,-7.2977591665e-04f,4.5874402876e-03f,4.8781740558e-03f,2.7909029694e-03f,7.4934102146e-04f,-2.2541557276e-04f,-3.1900687108e-04f,-1.1775507551e-04f};
  for(int k=8;k>0;k--)up[k]=up[k-1];
  up[0]=u;
  for(int j=35;j>=4;j--)down[j]=down[j-4];
  float center=sat(bias);
  for(int p=0;p<4;p++){
   float sum=0;
   for(int j=p;j<33;j+=4)sum+=h[j]*up[j/4];
   down[3-p]=sat(4*sum+bias)-center;
  }
  float y=0;
  for(int j=0;j<33;j++)y+=h[j]*down[3+j];
  return y;
 }
 Filter tone[4];
 float low=0,prev=0,now[90]={},target[90]={},step[90]={};
 int left=0;bool ready=false;
 // V2 only. Normalized Level 0.5 = S-Drive 0. Bass switch follows frequency, not button polarity.
 void set(sansamp::Controls c){
  auto norm=[](float x){return std::clamp(x,0.f,1.f);};
  auto interp=[&](float x,auto tab,int col){
   x=norm(x);int i=0;while(i<5&&pos[i+1]<x)i++;
   return tab[i][col]+(tab[i+1][col]-tab[i][col])*(x-pos[i])/(pos[i+1]-pos[i]);
  };
  for(int j=0;j<67;j++)target[j]=interp(c.drive,drives,j);
  target[67]=interp(c.blend,mix,0);
  target[68]=interp(c.blend,mix,1);
  target[69]=std::pow(10.f,(norm(c.level)-.5f)*2.44f);
  int ids[]={0,1,2+(c.voicing&1),c.bass_40hz?4:5};
  float p[]={c.treble,c.presence,c.mid,c.bass};
  for(int i=0;i<4;i++)for(int j=0;j<5;j++)target[70+5*i+j]=eq[ids[i]][int(100*norm(p[i])+.5f)][j];
  left=ready?240:0;
  for(int j=0;j<90;j++){if(!ready)now[j]=target[j];step[j]=(target[j]-now[j])/240;}
  ready=true;
 }
 float tick(float x){
  if(left){--left;for(int j=0;j<90;j++)now[j]=left?now[j]+step[j]:target[j];}
  float lin,u=pre.tick(x,now,&lin);
  float y=post.tick(clip(u,now[66]),now+22)+dd[7];
  float dry=xd[7];
  for(int i=7;i>0;i--){dd[i]=dd[i-1];xd[i]=xd[i-1];}
  dd[0]=lin;xd[0]=x;
  low+=.001307286f*(dry+prev-2*low);prev=dry;
  for(int i=0;i<4;i++)y=tone[i].tick(y,now+70+i*5);
  return now[67]*dry+now[68]*(1.584893f*low+now[69]*y);
 }
};
}
