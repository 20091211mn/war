// مازج صوت Last Shift (48kHz ستيريو). الأحداث تأتي من ls::World::sfxq، والحلقات (أجواء/مطاردة/نفس الوحش) بمعاملات مستمرة.
#pragma once
#include <vector>
#include <atomic>
#include <math.h>
#include <string.h>
#include "../gen/ls_audio.h"
struct LsMixer{
  struct V{ int snd; double pos; float vol,pitch,pan; };
  std::vector<V> v; std::atomic_flag lk=ATOMIC_FLAG_INIT; std::vector<V> pend;
  float tAmb=0,tChase=0,tBr=0,tBrPan=0; float cAmb=0,cChase=0,cBr=0; double pA=0,pC=0,pB=0;
  void lock(){ while(lk.test_and_set(std::memory_order_acquire)){} } void unlock(){ lk.clear(std::memory_order_release); }
  void push(int snd,float vol,float pitch,float pan){ lock(); if(pend.size()<64)pend.push_back({snd,0.0,vol,pitch,pan}); unlock(); }
  void loops(float a,float c,float b,float bp){ lock(); tAmb=a;tChase=c;tBr=b;tBrPan=bp; unlock(); }
  static inline float smp(int snd,double p){ uint32_t n=LSA_LEN[snd]; uint32_t i=(uint32_t)p; if(i>=n)return 0; uint32_t j=i+1<n?i+1:i; const uint8_t*d=LSA_DATA+(size_t)(LSA_OFF[snd]*2); int16_t a=(int16_t)(d[i*2]|(d[i*2+1]<<8)),b=(int16_t)(d[j*2]|(d[j*2+1]<<8)); float f=(float)(p-i); return (a+(b-a)*f)/32768.f; }
  static inline float lsmp(int snd,double&p,double step){ uint32_t n=LSA_LEN[snd]; p+=step; if(p>=n)p-=n; return smp(snd,p); }
  void mix(int16_t*out,int n){ lock(); for(auto&e:pend)v.push_back(e); pend.clear(); float ta=tAmb,tc=tChase,tb=tBr,tp=tBrPan; unlock();
    const double base=22050.0/48000.0; const float PI4=0.78539816f;
    for(int i=0;i<n;i++){ float L=0,R=0;
      cAmb+=(ta-cAmb)*0.0005f; cChase+=(tc-cChase)*0.0005f; cBr+=(tb-cBr)*0.0005f;
      if(cAmb>0.001f){ float s=lsmp(SN_AMBIENCE,pA,base)*cAmb*0.28f; L+=s;R+=s; }
      if(cChase>0.001f){ float s=lsmp(SN_CHASE,pC,base)*cChase*0.40f; L+=s;R+=s; }
      if(cBr>0.001f){ float s=lsmp(SN_BREATH,pB,base)*cBr; float a=(tp+1.f)*PI4; L+=s*cosf(a)*1.41f; R+=s*sinf(a)*1.41f; }
      for(size_t k=0;k<v.size();k++){ V&x=v[k]; float s=smp(x.snd,x.pos)*x.vol; float a=(x.pan+1.f)*PI4; L+=s*cosf(a)*1.41f; R+=s*sinf(a)*1.41f; x.pos+=base*x.pitch; }
      float m=0.8f; L*=m;R*=m; L=L/(1.f+fabsf(L)*0.35f); R=R/(1.f+fabsf(R)*0.35f); if(L>1)L=1;if(L<-1)L=-1;if(R>1)R=1;if(R<-1)R=-1; out[i*2]=(int16_t)(L*32000);out[i*2+1]=(int16_t)(R*32000); }
    for(size_t k=0;k<v.size();){ if(v[k].pos>=LSA_LEN[v[k].snd]){ v[k]=v.back(); v.pop_back(); } else k++; } }
};
