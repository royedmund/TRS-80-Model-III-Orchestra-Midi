// MIT. Bounded display requests; no arbitrary SysEx pass-through.
#pragma once
#include <cstdint>
#include <cstddef>
struct OledRequest {
 // 35-byte body: op, cable, value, two 16-byte space-padded ASCII lines.
 // 0 text, 1 knob, 2 fader, 3 voice, 4 init, 5 sound route, 6 input route, 7 release DAW session.
 static constexpr unsigned Body=35, Size=37;
 uint8_t data[Size]{};
 unsigned used=0;
 bool active=false;
 void start(){used=0;active=true;}
 void reset(){used=0;active=false;}
 bool byte(uint8_t b){if(!active||used>=Size)return false;data[used++]=b;return used==Size;}
 static uint16_t crc(const uint8_t*p,unsigned n){
  uint16_t c=0xffff;
  while(n--){c^=uint16_t(*p++)<<8;for(unsigned i=0;i<8;++i)c=c&0x8000?uint16_t((c<<1)^0x1021):uint16_t(c<<1);}
  return c;
 }
 bool valid()const{
  if(used!=Size||data[0]>7||data[1]>15||data[2]>127)return false;
  if(crc(data,Body)!=(uint16_t(data[35])<<8|data[36]))return false;
  for(unsigned i=3;i<Body;++i)if(data[i]<32||data[i]>126)return false;
  return true;
 }
 // Only fixed display formats. Return full F0/F7 framed message.
 unsigned sysex(uint8_t (&out)[52])const{
  if(!valid()||(data[0]>4&&data[0]!=7))return 0;
  unsigned n=0;
  const uint8_t prefix[]={0xf0,0,0x20,0x6b,0x7f,0x42};
  for(uint8_t b:prefix)out[n++]=b;
  if(data[0]==4||data[0]==7){const uint8_t init[]={2,0,0x40,0x6a,uint8_t(data[0]==4?0x21:0x20)};for(uint8_t b:init)out[n++]=b;}
  else{
   const uint8_t text[]={4,2,0x60};for(uint8_t b:text)out[n++]=b;
   // Logic-style two-line and control pages; transient modes need bench proof.
   if(data[0]==1||data[0]==2){const uint8_t icon[]={0x1f,uint8_t(data[0]+2),1,data[2],0,0};for(uint8_t b:icon)out[n++]=b;}
   else{const uint8_t opts[]={0x1f,7,1,0,0,0,0};for(uint8_t b:opts)out[n++]=b;}
   for(unsigned line=0;line<2;++line){out[n++]=uint8_t(line+1);unsigned len=line==0?10:16;
    while(len&&data[3+16*line+len-1]==32)--len;
    for(unsigned i=0;i<len;++i)out[n++]=data[3+16*line+i];
    out[n++]=0;
   }
  }
  out[n++]=0xf7;return n;
 }
};
inline uint8_t oled_cin(unsigned remaining){return remaining>3?4:uint8_t(4+remaining);}
// The confirmed Ableton session sends identity, connect, program query.
inline constexpr uint8_t oled_identity[]={0xf0,0x7e,0x7f,6,1,0xf7};
inline constexpr uint8_t oled_program[]={0xf0,0,0x20,0x6b,0x7f,0x42,1,0,0x40,1,0xf7};
// USB-MIDI 1.0 packets, one bounded 64-byte transfer on the MiniLab.
inline unsigned oled_packetize(uint8_t cable,const uint8_t*data,unsigned n,uint8_t (&out)[64]){
 if(cable>15||n<2||n>48||data[0]!=0xf0||data[n-1]!=0xf7)return 0;
 for(unsigned i=1;i+1<n;++i)if(data[i]>=128)return 0;
 unsigned pos=0;
 for(unsigned i=0;i<n;i+=3){
  unsigned left=n-i;
  out[pos++]=uint8_t((cable<<4)|oled_cin(left));out[pos++]=data[i];
  out[pos++]=left>1?data[i+1]:0;out[pos++]=left>2?data[i+2]:0;
 }
 return pos;
}
