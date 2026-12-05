#include "play_along.hpp"
#include <cassert>
int main(){
 PlayAlong a;assert(a.configure(0x8001,255,0,0)&&a.channel==14);
 assert(!a.backing(0x9e)&&a.backing(0x90)&&a.backing(0x99)&&!a.backing(0xf0));
 uint8_t note[]={9,0x90,60,99},off[]={8,0x80,60,0},pc[]={12,0xc0,7,0},bank[]={11,0xb0,0,87},mod[]={11,0xb0,1,55},bend[]={14,0xe0,0,80},other[]={9,0x91,60,99};
 MidiPacket m;assert(a.route(note,12,m)&&m.a==0x9e&&m.b==60&&m.c==99&&m.due==12);
 assert(a.route(off,13,m)&&m.a==0x8e);assert(!a.route(pc,0,m)&&!a.route(bank,0,m)&&!a.route(other,0,m));
 assert(a.route(mod,0,m)&&m.a==0xbe&&m.c==55);assert(a.route(bend,0,m)&&m.a==0xee);
 assert(a.setup(0,0).b==0&&a.setup(1,0).b==32&&a.setup(2,0).a==0xce);
 assert(a.configure(0xffff,0,4,0)&&a.channel==0&&!a.backing(0x90));assert(a.setup(2,0).b==4);
 assert(!a.configure(0xffff,255,0,0)&&!a.active());assert(!a.configure(0,9,0,0));assert(!a.configure(0,0,128,0));assert(!a.configure(0,0,0,9));
 const uint8_t file[]={'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k',0,0,0,12,0,0x90,60,100,0,0x99,36,100,0,0xff,0x2f,0};
 uint16_t mask;assert(PlayAlong::channelMask(file,sizeof file,mask)&&mask==0x201);
 assert(!PlayAlong::channelMask(file,sizeof file-1,mask));
}
