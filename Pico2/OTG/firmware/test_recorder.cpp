#include "recorder.hpp"
#include <cassert>
#include <vector>
int main(){
 std::vector<uint8_t> data(Recorder::Cap+2,0x55);Recorder r(data.data()+1);
 r.start(1000000);
 assert(r.event({11,0xb0,0,0,1000000}));
 assert(r.event({12,0xc0,7,0,1000000}));
 assert(r.event({9,0x90,60,100,1500000}));
 assert(r.event({14,0xe0,0,80,1750000}));
 assert(r.event({8,0x80,60,0,2000000}));
 assert(r.finish()&&r.valid&&r.used<Recorder::Cap);
 Smf s;assert(s.validate(r.buf,r.used)&&s.ppqn==480&&s.format==0);
 Smf::Event e;assert(s.next(e)==1&&e.meta==0x51&&e.tick==0);
 assert(s.next(e)==1&&e.status==0xb0&&e.a==0&&e.b==0);
 assert(s.next(e)==1&&e.status==0xc0&&e.a==7);
 assert(s.next(e)==1&&e.status==0x90&&e.tick==480);
 assert(s.next(e)==1&&e.status==0xe0&&e.tick==720);
 assert(s.next(e)==1&&e.status==0x80&&e.tick==960);
 unsigned n=0;while(s.next(e)==1)++n;assert(n==5&&e.meta==0x2f);
 uint8_t info[4],block[16];r.info(info);assert((unsigned(info[1])*256+info[0])==r.used);
 unsigned at=0;uint16_t crc=0xffff;while(at<r.used){r.block(block);for(auto v:block){if(at==r.used)break;assert(v==r.buf[at++]);crc=crc16(crc,v);}}
 assert(crc==r.checksum&&crc==(uint16_t(info[2])<<8|info[3]));r.info(info);assert(r.read==0);
 r.invalidate();r.info(info);assert(info[0]==0&&info[1]==0);
 r.start(0);while(r.event({9,0x90,60,100,0})){}assert(r.finish());assert(r.used<Recorder::Cap&&data.front()==0x55&&data.back()==0x55);
 assert(s.validate(r.buf,r.used));
}
