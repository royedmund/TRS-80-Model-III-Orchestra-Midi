#include "emt_profile.hpp"
#include "emt_routes.h"
#include <cassert>
#include <vector>
#include <array>
struct Out {
 std::vector<std::array<unsigned,4>> sent;
 std::vector<unsigned> sx;
 bool midi(uint8_t cin,uint8_t a,uint8_t b,uint8_t c){sent.push_back({cin,a,b,c});return true;}
 bool variator(uint8_t v){sx.push_back(v);return true;}
};
int main(){
 assert(emt_auto_routes(0x1c75,0x020b,4,4,64,64,255,255,255));
 assert(emt_auto_routes(0x1c75,0x020b,4,4,64,64,1,0,0));
 assert(!emt_auto_routes(0x1c75,0x020b,4,4,64,64,2,0,0));
 assert(!emt_auto_routes(0x3971,0x752d,1,1,8,8,255,255,255));
 assert(!emt_auto_routes(0x1c75,0x220b,4,4,64,64,255,255,255));
 EmtProfile e;Out o;assert(e.start(o,false));assert(o.sx.size()==6&&e.voice==0);
 auto n=o.sent.size();e.event(o,9,0x90,60,100);assert(o.sent.size()==n);
 e.event(o,9,0x99,37,100);assert(e.voice==1&&o.sent.back()[1]==0xc0&&o.sent.back()[2]==1);
 n=o.sent.size();e.event(o,8,0x89,37,0);assert(n==o.sent.size());
 e.event(o,0xb,0xb0,86,127);assert(o.sx.back()==7);
 e.event(o,0xb,0xb0,87,0);assert(o.sx.back()==0x19);
 e.event(o,0xb,0xb0,14,127);assert(o.sent.back()[2]==64&&o.sent.back()[3]==127);
 n=o.sent.size();e.event(o,0xb,0xb0,14,100);assert(n==o.sent.size());
 e.event(o,9,0x99,48,127);assert(e.selected()==48);
 n=o.sx.size();e.event(o,0xb,0xb0,89,0);assert(n==o.sx.size());
 e.event(o,9,0x99,51,127);assert(o.sent.back()[2]==123);
 assert(e.start(o,true));e.event(o,0xb,0xb0,31,63);
 e.event(o,9,0x90,60,100);assert(o.sent.back()[3]==50);
 e.event(o,8,0x80,60,64);assert(o.sent.back()[1]==0x90&&o.sent.back()[3]==0);
 e.event(o,0xb,0xb0,28,65);e.event(o,0xb,0xb0,118,127);assert(e.voice==1);
 uint8_t rgb[3];e.padColor(1,rgb);assert(rgb[1]==127);
 n=o.sent.size();e.select(o,1);assert(n==o.sent.size()&&e.homePage);
 e.select(o,57);assert(e.selected()==1);
 e.event(o,0xb,0xb0,116,64);assert(e.selected()==65);
 e.event(o,0xb,0xb0,117,127);assert(e.selected()==72);
 e.event(o,0xb,0xb0,116,0);assert(e.selected()==8);
 e.event(o,0xb,0xb0,28,67);assert(e.browse==11&&!e.homePage);
 e.event(o,0xb,0xb0,28,127);assert(e.browse==2);
}
