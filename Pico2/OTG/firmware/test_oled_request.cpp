#include "oled_request.hpp"
#include <cassert>
#include <cstring>
int main(){
 OledRequest r;r.start();uint8_t b[37]{};b[1]=2;b[2]=127;
 memset(b+3,' ',32);memcpy(b+3,"TRS-80",6);memcpy(b+19,"EMT-10",6);
 auto seal=[&](){auto c=OledRequest::crc(b,35);b[35]=c>>8;b[36]=c;};
 auto feed=[&](){r.start();for(unsigned i=0;i<37;++i)assert(r.byte(b[i])==(i==36));};
 seal();feed();assert(r.valid());uint8_t out[52];unsigned n=r.sysex(out);
 const uint8_t expected[]={0xf0,0,0x20,0x6b,0x7f,0x42,4,2,0x60,0x1f,7,1,0,0,0,0,1,'T','R','S','-','8','0',0,2,'E','M','T','-','1','0',0,0xf7};
 assert(n==sizeof expected&&!memcmp(out,expected,n));
 b[0]=2;seal();feed();assert(r.sysex(out)==n-1&&out[9]==0x1f&&out[10]==4&&out[12]==127);
 b[0]=5;seal();feed();assert(r.valid()&&!r.sysex(out));
 b[0]=4;seal();feed();assert(r.sysex(out)==12&&out[7]==0&&out[10]==0x21);
 b[0]=7;seal();feed();assert(r.sysex(out)==12&&out[10]==0x20);
 uint8_t usb[64];assert(oled_packetize(2,expected,sizeof expected,usb)==4*((sizeof expected+2)/3));
 assert(usb[0]==0x24&&usb[1]==0xf0&&usb[4]==0x24);
 unsigned tail=4*((sizeof expected+2)/3)-4;assert(usb[tail]==(0x20|oled_cin(sizeof expected%3?sizeof expected%3:3)));
 assert(oled_packetize(0,oled_identity,sizeof oled_identity,usb)==8&&usb[4]==7&&usb[7]==0xf7);
 assert(oled_packetize(0,oled_program,sizeof oled_program,usb)==16&&usb[12]==6&&usb[14]==0xf7);
 b[0]=0;memset(b+3,'A',32);seal();feed();assert(r.sysex(out)==47&&oled_packetize(0,out,47,usb)==64);
 b[0]=1;memset(b+3,'A',32);seal();feed();assert(r.sysex(out)==46&&out[45]==0xf7);
 b[3]=0;seal();feed();assert(!r.valid());
 b[3]=' ';seal();b[36]^=1;feed();assert(!r.valid());
 assert(oled_cin(4)==4&&oled_cin(3)==7&&oled_cin(2)==6&&oled_cin(1)==5);
}
