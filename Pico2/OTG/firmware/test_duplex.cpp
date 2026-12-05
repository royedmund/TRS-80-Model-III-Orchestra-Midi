#include "duplex.hpp"
#include <cassert>
int main(){
 DuplexTx t;uint8_t p[]={9,0x99,36,100};uint16_t crc=0xffff;for(auto x:p)crc=crc16(crc,x);
 t.start();for(auto x:p)assert(!t.byte(x));assert(!t.byte(crc>>8));assert(t.byte(crc));assert(t.valid());
 auto m=t.packet(123);assert(m.cin==9&&m.a==0x99&&m.due==123);
 t.data[5]^=1;assert(!t.valid());
 t.reset();assert(!t.byte(0));
 t.start();uint8_t bad[]={12,0xc0,4,1};crc=0xffff;for(auto x:bad){t.byte(x);crc=crc16(crc,x);}t.byte(crc>>8);t.byte(crc);assert(!t.valid());
 uint8_t real[]={15,0xf8,0,0},sx[]={4,0xf0,0x7e,0x7f};
 assert(duplexChannel(p)&&!duplexChannel(real)&&!duplexChannel(sx));
 PacketQueue<2> q;assert(q.push(m)&&q.push(m)&&!q.push(m));q.pop();assert(q.push(m));
 InputQueue<2> in;in.ingest(p,4,100);in.ingest(p,4,200);in.ingest(p,4,300);
 uint8_t frame[9];in.response(frame);assert(frame[0]==2);in.response(frame);assert(frame[0]==1&&frame[1]==100&&frame[6]==0x99);
 in.response(frame);assert(frame[0]==1&&frame[1]==200);in.response(frame);assert(frame[0]==0);
}
