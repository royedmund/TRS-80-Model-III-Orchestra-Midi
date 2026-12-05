// MIT. Record the GM1-routed channel events into an SMF0 in the shared file arena.
#pragma once
#include "upload.hpp"
#include "scheduler.hpp"
#include <cstring>
struct Recorder {
 static constexpr unsigned Cap=60000,Reserve=320;
 uint8_t* buf;unsigned used=0,read=0;uint64_t epoch=0,last=0;
 uint16_t channels=0,checksum=0;bool active=false,valid=false;
 explicit Recorder(uint8_t*p):buf(p){}
 void invalidate(){active=valid=false;used=read=0;}
 void start(uint64_t now){
  invalidate();epoch=now;last=0;channels=0;active=true;
  const uint8_t header[]={ 'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k',0,0,0,0,0,0xff,0x51,3,7,0xa1,0x20 };
  std::memcpy(buf,header,sizeof header);used=sizeof header;
 }
 static unsigned vlq(uint32_t n,uint8_t* dest){
  uint8_t tmp[4];unsigned len=0;tmp[len++]=n&127;
  while(n>>=7)tmp[len++]=uint8_t(128|(n&127));
  for(unsigned i=0;i<len;++i)dest[i]=tmp[len-1-i];
  return len;
 }
 bool event(const MidiPacket& p){
  if(!active||p.cin<8||p.cin>14||used+7>Cap-Reserve||p.due<epoch)return false;
  uint64_t tick=((p.due-epoch)*960+500000)/1000000;
  if(tick<last||tick-last>0x0fffffff)return false;
  used+=vlq(uint32_t(tick-last),buf+used);last=tick;channels|=uint16_t(1u<<(p.a&15));
  buf[used++]=p.a;buf[used++]=p.b;if(p.cin!=12&&p.cin!=13)buf[used++]=p.c;
  return true;
 }
 bool finish(){
  if(!active)return false;
  for(unsigned ch=0;ch<16;++ch)if(channels&(1u<<ch)){
   const uint8_t cc[]={64,66,67,123};
   for(auto c:cc){buf[used++]=0;buf[used++]=uint8_t(0xb0|ch);buf[used++]=c;buf[used++]=0;}
  }
  buf[used++]=0;buf[used++]=0xff;buf[used++]=0x2f;buf[used++]=0;
  unsigned n=used-22;for(unsigned i=0;i<4;++i)buf[18+i]=uint8_t(n>>(24-i*8));
  checksum=0xffff;for(unsigned i=0;i<used;++i)checksum=crc16(checksum,buf[i]);
  active=false;valid=true;read=0;return true;
 }
 // Adopt a validated MIDI file already in the shared arena for export.
 bool adopt(unsigned n){
  if(active||n<14||n>Cap)return false;
  invalidate();used=n;checksum=0xffff;
  for(unsigned i=0;i<used;++i)checksum=crc16(checksum,buf[i]);
  valid=true;return true;
 }
 void info(uint8_t (&out)[4]){
  unsigned n=valid?used:0;read=0;out[0]=uint8_t(n);out[1]=uint8_t(n>>8);out[2]=uint8_t(checksum>>8);out[3]=uint8_t(checksum);
 }
 void block(uint8_t (&out)[16]){for(auto&v:out)v=valid&&read<used?buf[read++]:0;}
};
