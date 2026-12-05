#include "oled_request.hpp"
#include <cassert>
#include <cstring>
int main(){
 OledRequest r;r.start();uint8_t b[37]{};b[1]=2;b[2]=127;
 memset(b+3,' ',32);memcpy(b+3,"TRS-80",6);memcpy(b+19,"EMT-10",6);
 auto seal=[&](){auto c=OledRequest::crc(b,35);b[35]=c>>8;b[36]=c;};
 auto feed=[&](){r.start();for(unsigned i=0;i<37;++i)assert(r.byte(b[i])==(i==36));};
 seal();feed();assert(r.valid());uint8_t out[52];unsigned n=r.sysex(out);
 const uint8_t expected[]={0xf0,0,0x20,0x6b,0x7f,0x42,4,2,0x60,0x1f,2,1,0,0,1,'T','R','S','-','8','0',0,2,'E','M','T','-','1','0',0,0xf7};
 assert(n==sizeof expected&&!memcmp(out,expected,n));
 b[0]=2;seal();feed();assert(r.sysex(out)==n+1&&out[9]==0x1f&&out[10]==4&&out[12]==127);
 b[0]=5;seal();feed();assert(r.valid()&&!r.sysex(out));
 b[0]=4;seal();feed();assert(r.sysex(out)==12);
 b[0]=7;seal();feed();assert(r.sysex(out)==12&&out[10]==0x20);
 b[0]=1;memset(b+3,'A',32);seal();feed();assert(r.sysex(out)==52&&out[51]==0xf7);
 b[3]=0;seal();feed();assert(!r.valid());
 b[3]=' ';seal();b[36]^=1;feed();assert(!r.valid());
 assert(oled_cin(4)==4&&oled_cin(3)==7&&oled_cin(2)==6&&oled_cin(1)==5);
}
