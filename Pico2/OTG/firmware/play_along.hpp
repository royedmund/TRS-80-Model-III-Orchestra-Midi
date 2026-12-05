// MIT. Independent GM1 accompaniment channel routing.
#pragma once
#include "duplex.hpp"
struct PlayAlong {
 uint8_t channel=255,program=0,source=0;
 bool active()const{return channel<16;}
 void clear(){channel=255;}
 static bool channelMask(const uint8_t* p,unsigned n,uint16_t& mask){
  Smf s;mask=0;if(!s.open(p,n))return false;Smf::Event e;int rc;
  while((rc=s.next(e))>0)if(e.status<0xf0)mask|=uint16_t(1u<<(e.status&15));
  return rc==0;
 }
 bool configure(uint16_t mask,uint8_t dest,uint8_t pc,uint8_t src){
  clear();if(pc>127||src>15||src==9)return false;
  if(dest==255){for(int i=15;i>=0;--i)if(i!=9&&!(mask&(1u<<i))){dest=uint8_t(i);break;}}
  if(dest>15||dest==9)return false;
  channel=dest;program=pc;source=src;return true;
 }
 bool backing(uint8_t status)const{return !active()||(status<0xf0&&(status&15)!=channel);}
 bool route(const uint8_t* p,uint64_t stamp,MidiPacket& out)const{
  if(!active()||!duplexChannel(p)||(p[1]&15)!=source||p[0]==12)return false;
  // Keep selected patch and prevent device/system or channel-mode changes.
  if(p[0]==11){switch(p[2]){
   case 1:case 2:case 4:case 7:case 10:case 11:case 64:case 65:case 66:case 67:case 68:case 69:case 91:case 93:case 120:case 121:case 123:break;
   default:return false;
  }}
  out={p[0],uint8_t((p[1]&0xf0)|channel),p[2],uint8_t(p[0]==13?0:p[3]),stamp};return true;
 }
 MidiPacket setup(unsigned step,uint64_t now)const{
  const uint8_t cc=uint8_t(0xb0|channel);
  if(step==0)return {11,cc,0,0,now};
  if(step==1)return {11,cc,32,0,now};
  if(step==2)return {12,uint8_t(0xc0|channel),program,0,now};
  if(step==3)return {11,cc,7,100,now};
  return {11,cc,10,64,now};
 }
};
