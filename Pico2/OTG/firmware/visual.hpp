// MIT. MIDI activity, not audio level. Header-only, independent of SDK.
#pragma once
#include <cstdint>
#include <cstring>
struct VisualActivity {
 uint8_t held[16][128]{}, peak[16]{}, peakNote[16]{}, rangePeak[16]{};
 void clear(){std::memset(held,0,sizeof held);std::memset(peak,0,sizeof peak);std::memset(peakNote,255,sizeof peakNote);std::memset(rangePeak,0,sizeof rangePeak);}
 void observe(uint8_t status,uint8_t a,uint8_t b){
  if(status<0x80||status>=0xf0||a>=128||b>=128)return;
  unsigned c=status&15;
  switch(status&0xf0){
   case 0x90:
    held[c][a]=b;
    if(c!=9&&b>rangePeak[a>>3])rangePeak[a>>3]=b;
    if(b&&b>=peak[c]){peak[c]=b;peakNote[c]=a;}
    break;
   case 0x80: held[c][a]=0;break;
   case 0xb0:
    if(a==120||a>=123){std::memset(held[c],0,sizeof held[c]);peak[c]=0;peakNote[c]=255;}
    break;
  }
 }
 // Pitch-range display: max recent/held note velocity per group of eight.
 // Ignore GM percussion channel 10 (note numbers identify drums, not pitch).
 // Independent peak state: legacy channel telemetry does not consume it.
 void ranges(uint8_t (&out)[16]){
  std::memcpy(out,rangePeak,16);std::memset(rangePeak,0,sizeof rangePeak);
  for(unsigned c=0;c<16;++c)if(c!=9)
   for(unsigned n=0;n<128;++n)if(held[c][n]>out[n>>3])out[n>>3]=held[c][n];
 }
 void snapshot(uint8_t (&out)[32]){
  for(unsigned c=0;c<16;++c){
   uint8_t v=peak[c],n=v?peakNote[c]:255;
   for(unsigned k=0;k<128;++k)if(held[c][k]>v){v=held[c][k];n=uint8_t(k);}
   out[2*c]=v;out[2*c+1]=n;peak[c]=0;peakNote[c]=255;
  }
 }
};
