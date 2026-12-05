#include "score_editor.hpp"
#include "recorder.hpp"
#include <cassert>
#include <vector>
static std::vector<uint8_t> file(const std::vector<std::vector<uint8_t>>& tracks){
 std::vector<uint8_t> b={'M','T','h','d',0,0,0,6,0,uint8_t(tracks.size()>1),0,uint8_t(tracks.size()),1,224};
 for(auto&t:tracks){b.insert(b.end(),{'M','T','r','k',0,0,0,uint8_t(t.size())});b.insert(b.end(),t.begin(),t.end());}return b;
}
int main(){
 auto b=file({{0,0xff,0x51,3,7,0xa1,0x20,0,0xc0,7,0,0x90,60,100,0x83,0x60,60,0,0,0xa0,60,40,0,0xff,0x2f,0},
              {0,0x99,36,100,0x83,0x60,0x89,36,0,0,0xff,0x2f,0}});
 auto orig=b;ScoreEditor e;assert(e.begin(b.data(),b.size()));uint8_t f[14];
 e.next(f);assert(f[0]==1&&f[1]==0&&f[10]==0xc0&&f[11]==7&&f[13]==1);
 assert(e.program(1));e.next(f);assert(f[10]==0x90&&f[11]==60&&f[12]==100);assert(!e.program(1));assert(e.velocity(8));assert(e.velocity(-8));
 assert(e.transpose(1));assert(e.rewind());
 e.next(f);assert(f[11]==8);e.next(f);assert(f[11]==61);
 e.next(f);assert(f[1]==1&&f[10]==0x99&&f[11]==36);
 e.next(f);assert(f[2]==0xe0&&f[3]==1&&f[10]==0x90&&f[11]==61&&f[12]==0);
 assert(!e.velocity(8));e.next(f);assert(f[10]==0xa0&&f[11]==61);
 e.next(f);assert(f[10]==0x89&&f[11]==36);e.next(f);assert(f[0]==0);
 e.previous(f);assert(f[0]==1&&f[10]==0x89);e.previous(f);assert(f[10]==0xa0);e.bottom(f);assert(f[10]==0x89);assert(e.rewind());e.previous(f);assert(f[10]==0xc0);e.previous(f);assert(f[10]==0xc0);
 assert(e.transpose(-1));assert(e.rewind());e.next(f);assert(e.program(-1));assert(b==orig);
 Recorder rec(b.data());assert(rec.adopt(b.size()));uint8_t info[4],block[16];rec.info(info);assert((unsigned(info[1])*256+info[0])==b.size());unsigned pos=0;while(pos<b.size()){rec.block(block);for(auto v:block){if(pos==b.size())break;assert(v==orig[pos++]);}}
 auto edge=file({{0,0x90,60,80,0,0x90,127,80,0,0xff,0x2f,0}});auto before=edge;assert(e.begin(edge.data(),edge.size()));assert(!e.transpose(1)&&edge==before);
 auto low=file({{0,0x90,0,80,0,0xff,0x2f,0}});before=low;assert(e.begin(low.data(),low.size()));assert(!e.transpose(-1)&&low==before);
 auto pc=file({{0,0xc0,127,0,0xff,0x2f,0}});assert(e.begin(pc.data(),pc.size()));e.next(f);assert(!e.program(1));assert(e.program(-1));assert(pc[24]==126);
 auto bad=orig;bad.pop_back();assert(!e.begin(bad.data(),bad.size()));e.next(f);assert(f[0]==2);
 std::vector<uint8_t> big(60001);assert(!e.begin(big.data(),big.size()));
}
