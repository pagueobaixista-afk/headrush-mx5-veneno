// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// AO900: audio callback e medidores
#include "epb_ao900.hpp"
#include <atomic>
namespace starcz_hook {
struct LabAudio {
  ao900::EpbAdapter amp;
  void* owner=nullptr;
  float g=0;
  unsigned last=0;   // vez do ultimo uso
  static unsigned peak(const float*x,int n){
    float p=0;for(int i=0;i<n;i++)p=std::max(p,std::abs(x[i]));
    return unsigned(std::min(p,8.f)*1000000);
  }
  void run(void* obj,uint32_t ni,float** in,uint32_t no,float** out,int n,uint32_t* fl,void* ctx,uint32_t aux){

    if(!obj||g_ao900_use_legacy||ni!=4||no!=6||n!=48||!in||!out||!fl||ao_i(obj,0x94ec)!=46 || ao_u8(obj,0x94e9)!=0 ||
       ao_i(obj,0x950c)!=0x450e5000 || ao_i(obj,0x9534)!=0x406eb852
      ||!in[0]||!in[1]||!out[0]||!out[1]||!out[2]||!out[3]||!out[4]||!out[5]){
      if(owner==obj){amp.running=false;g=0;}
      orig_combo(obj,ni,in,no,out,n,fl,ctx,aux);return;
    }
    auto f=[&](int k){return ao_f(obj,0x94ec+4*k);};
    const unsigned bits=ao_i(obj,0x9518);
    ao900::EpbControls p{f(5),f(6),f(9),f(10),f(7),f(19),f(16),f(15),f(14),f(13),f(12),f(22),float(bits&1),float((bits>>8)&1),bool(bits&65536)};
    float dry[2][48],wet[2][48];
    for(int c=0;c<2;c++)std::memcpy(dry[c],in[c],sizeof(dry[c]));
    orig_combo(obj,ni,in,no,out,n,fl,ctx,aux);
    bool on=!ao_u8(obj,0x95a4);   // bypass real do bloco Amp, medido na memoria em 22/12 (0x9470 nunca muda: o AO900 nao desligava)
    if(!on && g==0){amp.running=false;return;}
    float *x[]={dry[0],dry[1]},*y[]={wet[0],wet[1]};
    if(!amp.render(true,p,x,y,2,n))return;

    for(int j=0;j<n;j++){
      g+=std::clamp((on?1.f:0.f)-g,-1.f/240,1.f/240);
      for(int c=0;c<2;c++){
        int i=c;
        out[c][j]=dry[i][j]+g*(wet[i][j]-dry[i][j]);
      }
    }
  }
};
static LabAudio lab[4];
static unsigned lab_clk=0;
static void lab_process(void* obj,uint32_t ni,float** in,uint32_t no,float** out,int n,uint32_t* fl,void* ctx,uint32_t aux){
 ++lab_clk;
 for(auto& l:lab)if(l.owner==obj){l.last=lab_clk;l.run(obj,ni,in,no,out,n,fl,ctx,aux);return;}
 if(obj && ao_i(obj,0x94ec)==46){
   LabAudio* v=nullptr;
   for(auto& l:lab)if(!l.owner){v=&l;break;}
   if(!v){v=&lab[0];for(auto& l:lab)if(lab_clk-l.last>lab_clk-v->last)v=&l;}   // a parada ha mais tempo
   v->owner=obj;v->amp.running=false;v->g=0;v->last=lab_clk;v->run(obj,ni,in,no,out,n,fl,ctx,aux);return;
 }
 orig_combo(obj,ni,in,no,out,n,fl,ctx,aux);
}
}
