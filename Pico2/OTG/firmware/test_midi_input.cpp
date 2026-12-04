#include "midi_input.hpp"
#include <cassert>
int main(){
 InputQueue<2> q; uint8_t r[9];
 q.response(r);assert(r[0]==0&&r[8]==0);
 const uint8_t batch[]={9,0x90,60,100,0xf,0xf8,0x99,0x99,8,0x80,60,0};
 q.ingest(batch,sizeof batch,0x12345678);
 assert(q.count==2&&q.peak==2&&q.dropped==1);
 q.response(r);assert(r[0]==2&&q.count==2);
 q.response(r);assert(r[0]==1&&r[1]==0x78&&r[4]==0x12&&r[5]==9&&r[6]==0x90&&r[8]==100);
 q.response(r);assert(r[0]==1&&r[5]==15&&r[6]==0xf8&&r[7]==0&&r[8]==0);
 q.response(r);assert(r[0]==0);
 const uint8_t invalid[]={0x19,0x90,60,1,9,0x80,60,1,9,0x90,128,1,4,0xf0,0,0};
 q.ingest(invalid,sizeof invalid,0);assert(q.filtered==4&&q.count==0);
 q.ingest(invalid,3,0);assert(q.filtered==5);
 const uint8_t pc[]={12,0xc1,7,255};
 q.ingest(pc,4,0);q.response(r);assert(r[6]==0xc1&&r[7]==7&&r[8]==0);
 q.reset();assert(q.peak==0&&q.dropped==0&&q.filtered==0);
}
