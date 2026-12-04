// MIT. Bounded cable-zero USB MIDI 1.0 input queue.
#pragma once
#include <cstdint>
struct InputEvent { uint32_t us; uint8_t cin,a,b,c; };
inline bool validInput(const uint8_t *p){
 if(p[0]&0xf0)return false;
 const uint8_t k=p[0]&15,a=p[1],b=p[2],c=p[3];
 if(k>=8&&k<=14)return (a>>4)==k&&b<128&&((k==12||k==13)||c<128);
 if(k==2)return (a==0xf1||a==0xf3)&&b<128;
 if(k==3)return a==0xf2&&b<128&&c<128;
 if(k==5)return a==0xf6;
 if(k==15)return a==0xf8||a==0xfa||a==0xfb||a==0xfc||a==0xfe||a==0xff;
 return false;
}
template<unsigned N> struct InputQueue {
 static_assert(N>0,"nonempty queue");
 InputEvent items[N]{};
 unsigned head=0,count=0,peak=0;
 uint32_t dropped=0,filtered=0;
 bool overflow=false;
 void reset(){head=count=peak=0;dropped=filtered=0;overflow=false;}
 void ingest(const uint8_t *p,unsigned n,uint32_t us){
  if(n%4){++filtered;return;}
  for(unsigned i=0;i<n;i+=4){
   const uint8_t *v=p+i;
   if(!validInput(v)){++filtered;continue;}
   if(count==N){++dropped;overflow=true;continue;}
   const uint8_t k=v[0]&15;
   const bool one=k==5||k==15,two=k==2||k==12||k==13;
   items[(head+count)%N]={us,k,v[1],uint8_t(one?0:v[2]),uint8_t(one||two?0:v[3])};
   if(++count>peak)peak=count;
  }
 }
 bool pop(InputEvent &v){
  if(!count)return false;
  v=items[head];head=(head+1)%N;--count;return true;
 }
 void response(uint8_t (&out)[9]){
  for(auto &b:out)b=0;
  if(overflow){overflow=false;out[0]=2;return;}
  InputEvent v{};
  if(!pop(v))return;
  out[0]=1;
  for(unsigned i=0;i<4;++i)out[1+i]=uint8_t(v.us>>(8*i));
  out[5]=v.cin;out[6]=v.a;out[7]=v.b;out[8]=v.c;
 }
};
