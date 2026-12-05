#include "visual.hpp"
#include <cassert>
int main(){
 VisualActivity a; a.clear(); uint8_t f[32];
 a.snapshot(f); for(int i=0;i<16;i++){assert(f[2*i]==0);assert(f[2*i+1]==255);}
 a.observe(0x90,60,90);a.observe(0x90,64,110);a.observe(0x80,64,0);
 a.observe(0x99,36,127);a.observe(0x99,36,0);
 a.snapshot(f);assert(f[0]==110&&f[1]==64);assert(f[18]==127&&f[19]==36);
 a.snapshot(f);assert(f[0]==90&&f[1]==60);assert(f[18]==0&&f[19]==255);
 a.observe(0xb0,123,0);a.snapshot(f);assert(f[0]==0&&f[1]==255);
 a.observe(0x9f,127,127);a.snapshot(f);assert(f[30]==127&&f[31]==127);
 a.clear();a.snapshot(f);assert(f[30]==0&&f[31]==255);
 uint8_t bands[16];a.ranges(bands);for(auto v:bands)assert(v==0);
 a.observe(0x90,0,1);a.observe(0x91,60,90);a.observe(0x92,63,110);a.observe(0x82,63,0);
 a.observe(0x93,64,80);a.observe(0x99,127,127);a.observe(0x9f,127,99);
 a.snapshot(f);a.ranges(bands);assert(bands[0]==1&&bands[7]==110&&bands[8]==80&&bands[15]==99);
 a.ranges(bands);assert(bands[7]==90&&bands[15]==99);
 a.observe(0x81,60,0);a.observe(0x93,64,0);a.observe(0xbf,123,0);
 a.ranges(bands);assert(bands[7]==0&&bands[8]==0&&bands[15]==0);
 a.clear();a.ranges(bands);for(auto v:bands)assert(v==0);
}
