// MIT. 24 PPQN clock grid in scaled SMF ticks.
#pragma once
#include <cstdint>
struct BeatClock {
 uint32_t division=0;
 uint64_t next=0;
 bool begin(uint32_t ppqn){next=0;division=ppqn<=32767?ppqn:0;return division!=0;}
 static bool scale(uint64_t tick,uint64_t& out){
  if(tick>UINT64_MAX/24)return false;
  out=tick*24;return true;
 }
 bool beforeOrAt(uint64_t eventTick)const{return division&&next<=eventTick;}
 bool consume(){if(!division||next>UINT64_MAX-division)return false;next+=division;return true;}
};
