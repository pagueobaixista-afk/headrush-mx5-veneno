// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
#pragma once
#include "weights.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace vintage {
// 48 kHz mono. One instance per channel. Call set on audio thread at block boundary.
struct Controls {
 float knob[8]={.5f,1,.5f,.5f,.5f,.5f,.5f,.5f};
 int attack=0,grunt=0,lo=1,hi=1,dist=1; // neutral,cut,boost. Frequencies ascending
};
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
  float v=h[0]*x,d=clean[0]*x;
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
 float up[13]={},down[104]={},xd[12]={},dd[12]={};
 float clip(float u,float bias){
  static constexpr float h[97]={-1.4347199301e-05f,-2.0756380776e-05f,-2.0816426501e-05f,-8.5102424852e-06f,2.1757708266e-05f,7.3111881375e-05f,1.4393854097e-04f,2.2594873424e-04f,3.0322478801e-04f,3.5287474419e-04f,3.4772448787e-04f,2.6111861980e-04f,7.3419556289e-05f,-2.2073004100e-04f,-6.0577447817e-04f,-1.0409068663e-03f,-1.4596705438e-03f,-1.7747669531e-03f,-1.8885968977e-03f,-1.7090318802e-03f,-1.1687381043e-03f,-2.4526268499e-04f,1.0217278953e-03f,2.5199748165e-03f,4.0644748340e-03f,5.4101141955e-03f,6.2778051935e-03f,6.3926388803e-03f,5.5302286249e-03f,3.5653360203e-03f,5.1544520934e-04f,-3.4284747050e-03f,-7.8909949300e-03f,-1.2325990445e-02f,-1.6057004368e-02f,-1.8342302842e-02f,-1.8458783287e-02f,-1.5795428358e-02f,-9.9445764060e-03f,-7.7838100370e-04f,1.1501274350e-02f,2.6348451510e-02f,4.2899264103e-02f,6.0038071753e-02f,7.6497971413e-02f,9.0984879313e-02f,1.0231086089e-01f,1.0952059114e-01f,1.1199523168e-01f,1.0952059114e-01f,1.0231086089e-01f,9.0984879313e-02f,7.6497971413e-02f,6.0038071753e-02f,4.2899264103e-02f,2.6348451510e-02f,1.1501274350e-02f,-7.7838100370e-04f,-9.9445764060e-03f,-1.5795428358e-02f,-1.8458783287e-02f,-1.8342302842e-02f,-1.6057004368e-02f,-1.2325990445e-02f,-7.8909949300e-03f,-3.4284747050e-03f,5.1544520934e-04f,3.5653360203e-03f,5.5302286249e-03f,6.3926388803e-03f,6.2778051935e-03f,5.4101141955e-03f,4.0644748340e-03f,2.5199748165e-03f,1.0217278953e-03f,-2.4526268499e-04f,-1.1687381043e-03f,-1.7090318802e-03f,-1.8885968977e-03f,-1.7747669531e-03f,-1.4596705438e-03f,-1.0409068663e-03f,-6.0577447817e-04f,-2.2073004100e-04f,7.3419556289e-05f,2.6111861980e-04f,3.4772448787e-04f,3.5287474419e-04f,3.0322478801e-04f,2.2594873424e-04f,1.4393854097e-04f,7.3111881375e-05f,2.1757708266e-05f,-8.5102424852e-06f,-2.0816426501e-05f,-2.0756380776e-05f,-1.4347199301e-05f};
  for(int k=12;k>0;k--)up[k]=up[k-1];
  up[0]=u;
  for(int j=103;j>=8;j--)down[j]=down[j-8];
  float center=std::tanh(bias);
  for(int p=0;p<8;p++){
   float sum=0;
   for(int j=p;j<97;j+=8)sum+=h[j]*up[j/8];
   down[7-p]=std::tanh(8*sum+bias)-center;
  }
  // phase zero of current frame and previous subframes
  float y=h[0]*down[7];
  for(int j=1;j<97;j++)y+=h[j]*down[7+j];
  return y;
 }
 Filter tone[4];
 float now[68]={},target[68]={},start[68]={};
 int left=0;bool ready=false;
 void set(const Controls& c){
  float x[8];
  for(int i=0;i<8;i++)x[i]=std::min(1.f,std::max(0.f,c.knob[i]));
  int k=std::min(19,int(x[0]*20));
  for(int j=0;j<46;j++){
   float v=drives[k][j]+(20*x[0]-k)*(drives[k+1][j]-drives[k][j]);
   int r=std::min(3,int(x[0]*4)); const auto m=grid[3*std::clamp(c.attack,0,2)+std::clamp(c.grunt,0,2)];
   v+=m[r][j]+(4*x[0]-r)*(m[r+1][j]-m[r][j]);
   target[j]=v;
  }
  auto interp=[](float u,auto table,int col){
   int i=0;while(i<5&&points[i+1]<u)i++;
   return table[i][col]+(table[i+1][col]-table[i][col])*(u-points[i])/(points[i+1]-points[i]);
  };
  float m=curves[int(100*x[3]+.5f)][1],w=c.dist?interp(x[1],mix,1):0;
  target[46]=m*(1-w+w*curves[101+int(100*x[2]+.5f)][0]);
  target[47]=m*w*curves[101+int(100*x[2]+.5f)][1];
  int ids[]={0,1+std::max(0,std::min(c.lo,2)),4+std::max(0,std::min(c.hi,2)),7};
  for(int i=0;i<4;i++)for(int j=0;j<5;j++)target[48+5*i+j]=eq[ids[i]][int(100*x[4+i]+.5f)][j];
  left=ready?960:0;
  for(int j=0;j<68;j++){if(!ready)now[j]=target[j];start[j]=now[j];}
  ready=true;
 }
 float tick(float x){
  { uint32_t u; std::memcpy(&u, &x, 4); if ((u & 0x7F800000u) == 0x7F800000u) x = 0.0f; }
  if(left){
   --left;
   if(!left){for(int j=0;j<68;j++)now[j]=target[j];}
   else{float t=1.f-left*(1.f/960.f),s=t*t*(3.f-2.f*t);for(int j=0;j<68;j++)now[j]=start[j]+s*(target[j]-start[j]);}
  }
  float d,u=pre.tick(x,now,&d);
  float y=post.tick(clip(u,now[44]),now+22)+now[45]*xd[11];
  float d0=dd[11];
  for(int i=11;i>0;i--){dd[i]=dd[i-1];xd[i]=xd[i-1];}
  dd[0]=d;xd[0]=x;d=d0;
  y=now[46]*d+now[47]*y;
  for(int i=0;i<4;i++)y=tone[i].tick(y,now+48+5*i);
  return y;
 }
};
}

