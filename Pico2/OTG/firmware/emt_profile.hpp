// MIT. Yamaha EMT-10 performance control, documented Yamaha MIDI commands.
#pragma once
#include <cstdint>
#include <initializer_list>
struct EmtProfile {
 static constexpr uint8_t padProgram[15]={0,1,2,3,4,5,6,7,8,9,10,11,48,70,88};
 static constexpr const char* names[12]={"PIANO 1","PIANO 2","ELEC PIANO 1","ELEC PIANO 2","HARPSICHORD","GUITAR","STRINGS","BRASS","CHOIR","UPRIGHT BASS","ELEC BASS","SLAP BASS"};
 static constexpr const char* bassNames[4]={"OFF","UPRIGHT BASS","ELEC BASS","SLAP BASS"};
 uint8_t voice=0,browse=0,upper=0,bass=0,velocity=127;
 uint8_t pedals[3]={0,0,0};
 uint8_t bright=1,attack=1,poly=1,touch=0,bassOct=0;
 bool thru=false,dirty=true,colors=true,homePage=true;
 const char* line1="EMT-10";
 const char* line2=names[0];
 void show(const char*a,const char*b){line1=a;line2=b;dirty=true;homePage=false;}
 void home(){static constexpr const char* shortBass[]={"OFF","UPRIGHT","ELEC BASS","SLAP BASS"};show(bass?shortBass[bass]:"EMT-10",names[bass?upper:voice]);homePage=true;}
 static unsigned range(uint8_t v,unsigned n){return unsigned(v)*n/128;}
 template<class Out> bool panic(Out&o){
  for(uint8_t cc:{uint8_t(64),uint8_t(66),uint8_t(67),uint8_t(123)})if(!o.midi(0xb,0xb0,cc,0))return false;
  for(auto &p:pedals)p=0;
  return true;
 }
 template<class Out> bool start(Out&o,bool forward){
  *this=EmtProfile{};thru=forward;
  if(!o.midi(0xb,0xb0,124,0)||!panic(o)||!o.midi(0xc,0xc0,0,0))return false;
  for(uint8_t v:{uint8_t(8),uint8_t(0x18),uint8_t(0x41),uint8_t(0x50),uint8_t(0x60),uint8_t(0x70)})if(!o.variator(v))return false;
  home();return true;
 }
 template<class Out> bool select(Out&o,uint8_t p){
  if(p==selected()){home();return true;}
  if(p<12){voice=p;browse=p;bass=0;if(p<9)upper=p;}
  else if(p>=48&&p<=88){const uint8_t u=uint8_t((p-48)%16);if(u>8)return true;bass=uint8_t(1+(p-48)/16);upper=u;poly=1;}
  else return true;
  if(!panic(o)||!o.midi(0xc,0xc0,p,0))return false;
  colors=true;home();return true;
 }
 template<class Out> bool split(Out&o){return select(o,bass?uint8_t(48+16*(bass-1)+upper):upper);}
 template<class Out> bool event(Out&o,uint8_t cin,uint8_t st,uint8_t a,uint8_t v){
  if(a>127||v>127||cin!=(st>>4))return true;
  if((cin==8||cin==9)&&(st&15)==9){
   if(cin==9&&v&&a>=36&&a<=51){
    if(a==51){if(!panic(o))return false;show("PANIC","ALL NOTES OFF");return true;}
    return select(o,padProgram[a-36]);
   }return true;
  }
  if((st&15)!=0)return true;
  if(cin==8||cin==9){
   if(!thru)return true;
   // EMT-10 release via velocity-zero Note On; scale attack only.
   unsigned vel=cin==8||!v?0:(unsigned(v)*velocity+63)/127;
   if(cin==9&&v&&!vel)vel=1;
   return o.midi(9,0x90,a,uint8_t(vel));
  }
  if(cin!=0xb)return true;
  switch(a){
   case 28:{int d=int(v)-64;if(d){if(d>3)d=3;if(d< -3)d=-3;int n=int(browse)+d;browse=uint8_t((n+12)%12);show("SELECT",names[browse]);}return true;}
   case 118:return v>=64?select(o,browse):true;
   case 86:{uint8_t x=uint8_t(range(v,3));if(x==bright)return true;bright=x;show("BRIGHTNESS",x==0?"MELLOW":x==1?"NEUTRAL":"BRIGHT");return o.variator(uint8_t(9-x));}
   case 87:{uint8_t x=uint8_t(range(v,3));if(x==attack)return true;attack=x;show("ATTACK",x==0?"SLOW":x==1?"NEUTRAL":"FAST");return o.variator(uint8_t(0x19-x));}
   case 89:{uint8_t x=v>=64;if(!x&&bass){show("POLYPHONY","EXIT SPLIT FIRST");return true;}if(x==poly)return true;poly=x;show("POLYPHONY",x?"8 NOTES":"4 NOTES");return o.variator(uint8_t(0x40+x));}
   case 90:{uint8_t x=v>=64;if(x==touch)return true;touch=x;show("TOUCH",x?"96 = MF":"64 = MF");return o.variator(uint8_t(0x50+x));}
   case 110:{uint8_t x=v>=64;if(x==bassOct)return true;bassOct=x;show("BASS OCT",x?"DOWN":"NORMAL");return o.variator(uint8_t(0x60+x));}
   case 111:{uint8_t x=uint8_t(range(v,12));if(!bass&&x==voice)return true;return select(o,x);}
   case 116:{uint8_t x=uint8_t(range(v,4));if(x==bass)return true;return select(o,x?uint8_t(48+16*(x-1)+upper):upper);}
   case 117:{uint8_t x=uint8_t(range(v,9));if(x==upper&& (bass||voice==x))return true;return select(o,bass?uint8_t(48+16*(bass-1)+x):x);}
   case 31:velocity=v;if(thru){show("VELOCITY",v<43?"SOFT":v<86?"MEDIUM":"FULL");return true;}
    {uint8_t x=v>=64;if(x==touch)return true;touch=x;show("TOUCH",x?"96 = MF":"64 = MF");return o.variator(uint8_t(0x50+x));}
   case 14:case 15:case 30:case 64:case 66:case 67:{
    unsigned i=(a==14||a==64)?0:(a==15||a==66)?1:2;
    uint8_t x=v>=64?127:0;
    if(pedals[i]==x)return true;
    pedals[i]=x;const char* lbl[]={ "SUSTAIN","SOSTENUTO","SOFT PEDAL" };
    const uint8_t cc[]={64,66,67};show(lbl[i],x?"ON":"OFF");return o.midi(0xb,0xb0,cc[i],x);
   }
   default:return true;
  }
 }
 uint8_t selected()const{return bass?uint8_t(48+16*(bass-1)+upper):voice;}
 void padColor(unsigned i,uint8_t (&rgb)[3])const{
  rgb[0]=rgb[1]=rgb[2]=0;
  if(i==15){rgb[0]=100;return;}
  if(padProgram[i]==selected()){rgb[1]=127;return;}
  if(i<6)rgb[2]=60;
  else if(i<9){rgb[0]=45;rgb[2]=60;}
  else if(i<12){rgb[0]=70;rgb[1]=25;}
  else {rgb[1]=35;rgb[2]=45;}
 }
};
