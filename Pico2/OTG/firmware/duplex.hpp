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
