// MIT. Exercise the unchanged legacy file upload and SMF parser.
#include "upload.hpp"
#include <cassert>
#include <vector>
#include <algorithm>
#include <cstdio>
using Bytes=std::vector<uint8_t>;
static uint8_t seal(Upload& u,const Bytes& b,bool corrupt=false){
 uint16_t c=0xffff;for(auto v:b)c=crc16(c,v);
 assert(u.byte(uint8_t(c>>8))==0);
 return u.byte(uint8_t(c)^uint8_t(corrupt));
}
static uint8_t begin(Upload&u,uint32_t n,bool corrupt=false){
 assert(u.byte(0xa5)==6);
 Bytes b;for(unsigned i=0;i<4;++i)b.push_back(uint8_t(n>>(8*i)));
 for(auto v:b)assert(u.byte(v)==0);
 return seal(u,b,corrupt);
}
static uint8_t block(Upload&u,const Bytes&b,bool corrupt=false){
 assert(u.byte(0x42)==0);
 for(auto v:b)assert(u.byte(v)==0);
 return seal(u,b,corrupt);
}
static void track(Bytes& f,const Bytes&t){
 f.insert(f.end(),{'M','T','r','k'});
 uint32_t n=t.size();for(int i=3;i>=0;--i)f.push_back(uint8_t(n>>(8*i)));
 f.insert(f.end(),t.begin(),t.end());
}
int main(){
 uint16_t c=0xffff;for(uint8_t b:Bytes{'1','2','3','4','5','6','7','8','9'})c=crc16(c,b);
 assert(c==0x29b1);
 Bytes arena(FileCap+2,0xa7);Upload u(arena.data()+1);
 assert(begin(u,20,true)==0x16&&u.phase==Upload::Idle);
 assert(begin(u,13)==0x17&&u.phase==Upload::Idle);
 assert(begin(u,FileCap+1)==0x17&&u.phase==Upload::Idle);
 Bytes f={'M','T','h','d',0,0,0,6,0,0,0,1,0,96};
 Bytes t={0,0xc0,0,0,0x90,60,100};
 for(unsigned i=0;i<45;++i){t.insert(t.end(),{1,uint8_t(60+i%12),80});}
 t.insert(t.end(),{96,0x80,60,0,0,0xff,0x2f,0});
 track(f,t);
 assert(f.size()>128&&f.size()<256);
 assert(begin(u,uint32_t(f.size()))==6);
 Bytes a(f.begin(),f.begin()+128),b(f.begin()+128,f.end());
 assert(block(u,a)==6&&u.used==128&&u.phase==Upload::Block);
 assert(block(u,b,true)==0x16&&u.used==128&&u.phase==Upload::Block);
 assert(block(u,b)==6&&u.used==f.size()&&u.phase==Upload::Ready);
 assert(std::equal(f.begin(),f.end(),arena.begin()+1));
 Smf s;assert(s.validate(u.file,u.size)&&s.format==0&&s.ppqn==96);
 Smf::Event e;unsigned count=0;while(s.next(e)==1)++count;assert(count==49);
 assert(!s.validate(f.data(),f.size()-1));
 assert(u.byte(0x18)==0x12&&u.phase==Upload::Idle&&u.used==0);
 Bytes m={'M','T','h','d',0,0,0,6,0,1,0,2,0,96};
 track(m,{0,0xff,0x51,3,7,0xa1,0x20,96,0xff,0x2f,0});
 track(m,{0,0x99,36,100,96,0x89,36,0,0,0xff,0x2f,0});
 assert(s.validate(m.data(),m.size())&&s.format==1);
 assert(s.next(e)==1&&e.status==0xff&&e.meta==0x51&&e.tick==0);
 assert(s.next(e)==1&&e.status==0x99&&e.tick==0);
 assert(s.next(e)==1&&e.meta==0x2f&&e.tick==96);
 assert(s.next(e)==1&&e.status==0x89&&e.tick==96);
 assert(s.next(e)==1&&e.meta==0x2f&&s.next(e)==0);
 assert(begin(u,FileCap)==6);
 Bytes full(128,0x5a);
 for(unsigned i=0;i<FileCap/128;++i)assert(block(u,full)==6);
 assert(u.phase==Upload::Ready&&u.used==FileCap);
 assert(arena.front()==0xa7&&arena.back()==0xa7);
 assert(u.byte(0x18)==0x12);
 assert(begin(u,129)==6&&block(u,full)==6);
 assert(u.byte(0x18)==0x12&&u.phase==Upload::Idle);
 std::puts("GM legacy upload, CRC retry, SMF format 0/1, cancel and capacity tests passed");
}
