#include "beat_clock.hpp"
#include "smf.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 for(uint32_t ppqn: {1u,7u,96u,480u,32767u}){
  BeatClock b;assert(b.begin(ppqn));SmfTime t;t.ppqn=ppqn*24;
  uint64_t end=0;assert(BeatClock::scale(ppqn*4,end));
  unsigned count=0;
  while(b.beforeOrAt(end)){
   assert(t.advance(b.next));assert(t.us==uint64_t(count)*500000/24);
   ++count;assert(b.consume());
  }
  assert(count==97&&t.us==2000000);
 }
 BeatClock b;assert(b.begin(7));SmfTime t;t.ppqn=168;
 uint64_t change=0;assert(BeatClock::scale(1,change));
 while(b.beforeOrAt(change)){assert(t.advance(b.next));assert(b.consume());}
 assert(t.advance(change));t.tempo=400000;
 assert(t.advance(b.next));assert(t.us==(24ULL*500000+(b.next-24)*400000)/168);
 assert(!BeatClock::scale(UINT64_MAX,change));
 assert(!b.begin(0));assert(!b.consume());
 assert(!b.begin(32768));assert(!b.consume());
 assert(b.begin(96));b.next=UINT64_MAX;assert(!b.consume());
 std::puts("MIDI clock grid, rational tempo and boundary tests passed");
}
