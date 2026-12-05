// MIT. Bounded in-place SMF editor. File bytes remain in shared arena.
#pragma once
#include "smf.hpp"
#include <cstring>
struct ScoreEditor {
 static constexpr unsigned Cap=60000;
 uint8_t* buf=nullptr;unsigned size=0;
 Smf cursor;Smf::Event selected{};unsigned index=0;bool eof=false;
 bool active()const{return size!=0;}
 void discard(){size=0;buf=nullptr;selected={};index=0;eof=false;}
 bool begin(uint8_t* p,unsigned n){
  discard();if(n<14||n>Cap||!cursor.validate(p,n))return false;
  buf=p;size=n;return true;
 }
 bool rewind(){selected={};index=0;eof=false;return active()&&cursor.open(buf,size);}
 void next(uint8_t (&frame)[14]){
  std::memset(frame,0,sizeof frame);selected={};
  if(!active()){frame[0]=2;return;}
  Smf::Event e;int rc;
  while((rc=cursor.next(e))>0){
   if(e.status>=0xf0)continue;
   selected=e;++index;eof=false;frame[0]=1;frame[1]=e.track;
   for(unsigned i=0;i<8;++i)frame[2+i]=uint8_t(e.tick>>(8*i));
   frame[10]=e.status;frame[11]=e.a;frame[12]=e.b;frame[13]=e.n;return;
  }
  eof=true;if(rc<0)frame[0]=2;
 }
 void previous(uint8_t (&frame)[14]){
  unsigned target=index>1&&!eof?index-1:index?index:1;
  if(!rewind()){std::memset(frame,0,sizeof frame);frame[0]=2;return;}
  do{next(frame);}while(frame[0]==1&&index<target);
 }
 void bottom(uint8_t (&frame)[14]){
  if(!rewind()){std::memset(frame,0,sizeof frame);frame[0]=2;return;}
  do{next(frame);}while(frame[0]==1);
  previous(frame);
 }
 // Preserve timing, running status, track layout, note pairs and all
 // other data. Channel 10 drum note numbers are not transposed.
 bool transpose(int delta){
  if(!active()||(delta!=1&&delta!=-1))return false;
  selected={};
  for(unsigned pass=0;pass<2;++pass){
   if(!cursor.open(buf,size))return false;
   Smf::Event e;int rc;
   while((rc=cursor.next(e))>0){
    unsigned type=e.status&0xf0;
    if((e.status&15)==9||(type!=0x80&&type!=0x90&&type!=0xa0))continue;
    int note=int(e.a)+delta;
    if(note<0||note>127){rewind();return false;}
    if(pass)buf[e.data-buf]=uint8_t(note);
   }
   if(rc<0){rewind();return false;}
  }
  return rewind();
 }
 bool program(int delta){
  if(!active()||(delta!=1&&delta!=-1)||(selected.status&0xf0)!=0xc0||(selected.status&15)==9||!selected.data)return false;
  int v=int(selected.a)+delta;if(v<0||v>127)return false;
  buf[selected.data-buf]=uint8_t(v);selected.a=uint8_t(v);return true;
 }
 bool velocity(int delta){
  if(!active()||(delta!=8&&delta!=-8)||(selected.status&0xf0)!=0x90||!selected.b||!selected.data)return false;
  int v=int(selected.b)+delta;if(v<1)v=1;if(v>127)v=127;
  buf[selected.data-buf+1]=uint8_t(v);selected.b=uint8_t(v);return true;
 }
};
