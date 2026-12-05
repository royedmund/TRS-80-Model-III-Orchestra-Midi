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
 MidiPacket out[3];uint8_t bank[]={11,0xb3,0,87},lsb[]={11,0xb3,32,64},pc[]={12,0xc3,7,0};
 assert(thruPackets(ThruPolicy::Off,bank,123,out)==0);
 assert(thruPackets(ThruPolicy::Transparent,bank,123,out)==1&&out[0].c==87);
 assert(thruPackets(ThruPolicy::GM1,bank,123,out)==1&&out[0].c==0&&bank[3]==87);
 assert(thruPackets(ThruPolicy::GM1,lsb,123,out)==1&&out[0].c==0&&lsb[3]==64);
 assert(thruPackets(ThruPolicy::GM1,pc,123,out)==3);
 assert(out[0].a==0xb3&&out[0].b==0&&out[0].c==0);
 assert(out[1].a==0xb3&&out[1].b==32&&out[1].c==0);
 assert(out[2].a==0xc3&&out[2].b==7&&out[2].due==123);
 PacketQueue<3> routed;assert(routed.push(m));assert(!queueThru(routed,out,3)&&routed.used==1);
 routed.clear();assert(queueThru(routed,out,3)&&routed.used==3);
 assert(thruPackets(ThruPolicy::Transparent,pc,123,out)==1&&out[0].a==0xc3);
 assert(thruPackets(ThruPolicy::GM1,p,123,out)==1&&out[0].a==0x99&&out[0].b==36&&out[0].c==100);
 uint8_t pedal[]={11,0xb0,64,127},bend[]={14,0xe0,1,96};
 assert(thruPackets(ThruPolicy::GM1,pedal,123,out)==1&&out[0].c==127);
 assert(thruPackets(ThruPolicy::GM1,bend,123,out)==1&&out[0].b==1&&out[0].c==96);
 assert(thruPackets(ThruPolicy::GM1,sx,123,out)==0);
 in.ingest(bank,4,200);in.response(frame);assert(frame[8]==87);
}
