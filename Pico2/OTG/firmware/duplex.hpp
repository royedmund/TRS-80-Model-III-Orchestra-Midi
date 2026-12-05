// MIT. Generic MIDI duplex bench protocol. UART-only, never forwarded as control data.
#pragma once
#include "scheduler.hpp"
#include "upload.hpp"
#include "midi_input.hpp"
struct DuplexTx {
 uint8_t data[6]{};unsigned used=0;bool active=false;
 void start(){used=0;active=true;}
 void reset(){used=0;active=false;}
 bool byte(uint8_t v){if(!active||used>=6)return false;data[used++]=v;return used==6;}
 bool valid()const{
  if(used!=6||data[0]<8||data[0]>14||!validInput(data))return false;
  if((data[0]==12||data[0]==13)&&data[3])return false;
  uint16_t c=0xffff;for(unsigned i=0;i<4;++i)c=crc16(c,data[i]);
  return c==(uint16_t(data[4])<<8|data[5]);
 }
 MidiPacket packet(uint64_t now)const{return {data[0],data[1],data[2],data[3],now};}
};
inline bool duplexChannel(const uint8_t* p){return p[0]>=8&&p[0]<=14&&validInput(p);}

// Route only the echo copy. Input capture remains byte-for-byte unchanged.
// GM mode normalises both bank selectors and prefixes each Program Change
// with bank zero, including when a receiver retained a previous bank.
enum class ThruPolicy : uint8_t { Off, Transparent, GM1 };
inline unsigned thruPackets(ThruPolicy policy,const uint8_t* p,uint64_t now,MidiPacket (&out)[3]){
 if(policy==ThruPolicy::Off||!duplexChannel(p))return 0;
 MidiPacket m={p[0],p[1],p[2],uint8_t(p[0]==12||p[0]==13?0:p[3]),now};
 if(policy==ThruPolicy::GM1){
  if(m.cin==11&&(m.b==0||m.b==32))m.c=0;
  if(m.cin==12){
   uint8_t status=uint8_t(0xb0|(m.a&15));
   out[0]={11,status,0,0,now};out[1]={11,status,32,0,now};out[2]=m;return 3;
  }
 }
 out[0]=m;return 1;
}
template<size_t N> bool queueThru(PacketQueue<N>& q,const MidiPacket (&out)[3],unsigned n){
 if(n>3||n>N-q.used)return false;
 for(unsigned i=0;i<n;++i)q.push(out[i]);
 return true;
}
