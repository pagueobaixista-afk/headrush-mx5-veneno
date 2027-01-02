// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace ao900 {
inline float db(float x){return expf(.115129255f*x);}
inline float taper(float x,float a,float b,float c,float d,float e){
 float v[]={a,b,c,d,e};x=std::clamp(x,0.f,1.f)*4;int i=std::min(3,int(x));return v[i]+(x-i)*(v[i+1]-v[i]);
}
struct Filter {
 float b=1,c=0,d=0,u=0,v=0,s=0,t=0;
 void set(float f,float q,float gain,int shelf=0){
 float w=f*.000130899694f,A=db(gain*.5f),x=cosf(w),a=sinf(w)/(2*q),r=1/(1+a/A);
 b=(1+a*A)*r;c=u=-2*x*r;d=(1-a*A)*r;v=(1-a/A)*r;
 if(shelf){
 float P=A+1,M=A-1,k=2*sqrtf(A)*a,j=shelf;
 r=1/(P-j*M*x+k);
 b=A*(P+j*M*x+k)*r;c=-2*A*(j*M+P*x)*r;d=A*(P+j*M*x-k)*r;
 u=2*(j*M-P*x)*r;v=(P-j*M*x-k)*r;
 }
 }
 float tick(float x){float y=x*b+s;s=c*x-u*y+t;t=d*x-v*y+1e-20f;return y;}
};
struct Channel {
 Filter post[2][4],eq[6],bite,growl,lowTrim;
 float lp=0,sub=0,hp=0,env=0,last=0,delay=0;
 float gain=1,lev=1,mix=1,mod=0,lo=1,hi=1,make=1,th=1,comp=0;
 void init(){
 lowTrim.set(320,.68f,-3.6f,-1);post[0][0].set(142,.472,11.258);post[0][1].set(576,.579,-21.976);
 post[0][2].set(1662,.321,12.145);post[0][3].set(11607,.512,-31.895);
 post[1][0].set(132,.376,7.736);post[1][1].set(466,2.712,-1.774);
 post[1][2].set(730,.906,-2.409);post[1][3].set(11938,.848,-16.241);
 }
 // Gain, Drive, Mod, Blend, Level, Comp, six EQ sliders, Bite, Growl
 void set(const float* p){
 gain=taper(p[0],0,.247f,1,2.89f,4.23f);lev=taper(p[4],0,.283f,1,1.689f,2.081f);
 lo=1.44f*db(taper(p[1],-10.8f,-8.8f,0,2.4f,3.1f));
 hi=3.2f*db(taper(p[1],-13.4f,-11.2f,0,7.1f,13.8f));
 mod=taper(p[2],0,.12f,.385f,.735f,1);mix=p[3];
 make=db(taper(p[5],0,.56f,7,13.16f,13.49f));
 th=.17f*db(taper(p[5],0,-4,-15,-28,-29));comp=p[5]>.01f?1.f:0.f;
 float fc[]={80,270,585,1550,3850,1900},q[]={.65f,.9f,1.1f,1,1,.65f},g[]={19,12,11.2f,11.2f,11.7f,20};
 for(int i=0;i<6;i++)eq[i].set(fc[i],q[i],g[i]*(2*p[6+i]-1),i==0?-1:i==5?1:0);
 bite.set(1450,.48f,p[12]*(10+3*p[13]));growl.set(245,.55f,7*p[13],-1);
 }
 static float clip(float x,float a){
 float z=std::clamp(x,-a,a);return z;
 }
 float tick(float x){
 { uint32_t u; std::memcpy(&u, &x, 4); if ((u & 0x7F800000u) == 0x7F800000u) x = 0.0f; }
 x*=gain;hp+=.022f*(x-hp);
 float e=fabsf(x-hp);env+=(e-env)*(e>env?.007f:.000149f);
 float r=comp && env>th?th/env:1; x*=make*sqrtf(r*sqrtf(r));
 float dry=delay;delay=x;
 float w=growl.tick(bite.tick(x));sub+=.0055f*(w-sub);w-=sub;lp+=.055f*(w-lp);
 w=hi*(w-lp)+lo*lp;
 float a=0,b=0;
 // 2x interpolation with triangular decimation
 for(int j=0;j<2;j++){
 float h=j?.0225f:.024f;
 float y=.25f*(clip(last,h)+2*clip(.5f*(last+w),h)+clip(w,h));
 for(auto &f:post[j])y=f.tick(y);
 if(j)b=y*1.64f;else a=y*1.28f;
 }
 last=w;
 float y=dry*(1-mix)+lev*mix*lowTrim.tick(a+(b-a)*mod);
 for(auto &f:eq)y=f.tick(y);
 return std::clamp(y,-.88f,.88f);
 }
};
struct Engine {
 Channel ch[2];float p[14]={};bool ready=false;
 void run(float* target,float** in,float** out,unsigned n,int frames){
 bool change=!ready;
 for(int i=0;i<14;i++){
 float delta=target[i]-p[i];if(delta!=0)change=true;
 p[i]=!ready||fabsf(delta)<.0001f?target[i]:p[i]+std::clamp(delta,-.04f,.04f);
 }
 for(unsigned k=0;k<n;k++){
 if(!ready)ch[k].init();
 if(change)ch[k].set(p);
 for(int i=0;i<frames;i++)out[k][i]=ch[k].tick(in[k][i]);
 }
 if(n==1){if(!ready)ch[1].init();if(change)ch[1].set(p);}
 ready=true;
 }
};
}

