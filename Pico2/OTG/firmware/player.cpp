// MIT. Experimental native USB MIDI player for MIDIPLAY/CMD.
#include <cstdio>
#include <cstdint>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "usb_hcd.h"
#include "otg_midi.h"
#include "upload.hpp"
#include "live_midi.hpp"
#include "scheduler.hpp"
#include "beat_clock.hpp"
#include "midi_input.hpp"
#include "duplex.hpp"
#include "recorder.hpp"
#include "score_editor.hpp"
#include "play_along.hpp"
#include "oled_request.hpp"
#include "emt_profile.hpp"
#include <cstring>
static EmtProfile emt;
static bool emtActive=false;
static uint64_t emtNextPoll=0,emtNextFeedback=0,emtHomeAt=0;
static unsigned emtLed=16;
static uint8_t emtLedCache[16][3];
static const char *emtLastLine1=nullptr,*emtLastLine2=nullptr;
struct EmtMetrics {uint32_t polls=0,naks=0,packets=0,events=0,notes=0,cc=0,frames=0,leds=0,beats=0;uint64_t lastPoll=0,maxGap=0,maxPass=0,started=0;};
static EmtMetrics emtMetrics;
static void emtReport(const char* reason){
 printf("EMT END=%s elapsedMs=%llu polls=%lu nak=%lu packets=%lu events=%lu notes=%lu cc=%lu oled=%lu rgb=%lu heartbeat=%lu maxPollGapUs=%llu maxInputPassUs=%llu\n",reason,(unsigned long long)((time_us_64()-emtMetrics.started)/1000),(unsigned long)emtMetrics.polls,(unsigned long)emtMetrics.naks,(unsigned long)emtMetrics.packets,(unsigned long)emtMetrics.events,(unsigned long)emtMetrics.notes,(unsigned long)emtMetrics.cc,(unsigned long)emtMetrics.frames,(unsigned long)emtMetrics.leds,(unsigned long)emtMetrics.beats,(unsigned long long)emtMetrics.maxGap,(unsigned long long)emtMetrics.maxPass);
}
static OledRequest oled;
static bool oledDiscard=false;
static InputQueue<256> inputQueue;
static bool monitor=false,duplex=false;
static ThruPolicy duplexPolicy=ThruPolicy::Off;
static bool duplexClosePending=false;
static DuplexTx duplexTx;
static uint8_t duplexFrame[9];static unsigned duplexReplyPos=9;
static uint64_t duplexReplyAt=0;
static uint32_t duplexEcho=0,duplexRejected=0,duplexTxCount=0;
static uint32_t inPolls=0,inNaks=0,inPackets=0,inBytes=0,inFaults=0,inReplies=0,inReplyBytes=0;
static bool inputReport=false;
static const char* inputEnd="none";
static uint64_t inputEpoch=0,nextInputPoll=0;
static LiveMidi liveMidi;
static PacketQueue<128> liveQueue;
static MidiPacer pacer;
static TimingStats timing,clockTiming;
static BeatClock beatClock;
static bool clockOut=false,clockStarted=false,clockStopPending=false;
static uint64_t eventGrid=0;
static bool live=false,liveClosing=false,liveDiscard=false,liveSysexOpen=false,reportPending=false;
static uint32_t liveOverflow=0;
static uint64_t usbMaxUs=0;
static uint8_t gmPart=0;
#ifdef MIDI_VISUAL
#include "visual.hpp"
static VisualActivity activity;
static uint8_t rangeFrame[17];static unsigned rangePos=17;
static uint64_t rangeAt=0;
#endif
#ifndef SERIAL_BAUD
#define SERIAL_BAUD 19200
#endif
static uint8_t arena[FileCap];
static Upload upload(arena);
static Recorder recorder(arena);
static ScoreEditor scoreEditor;
static PlayAlong along;
static TimingStats alongTiming;
static bool alongReport=false,alongTurn=true;
static unsigned alongSetup=0,alongConfigPos=0;
static uint8_t alongConfig[5];
static uint16_t alongMask=0;
static bool alongSelecting=false;
static uint64_t alongPollAt=0;
static uint32_t alongFiltered=0;
static bool recordClosing=false;
static Smf smf;
static SmfTime timeline;
static Smf::Event ev;
static constexpr unsigned N=8192,M=N-1;
static uint8_t rx[N];
static volatile unsigned head=0,tail=0;
static volatile bool lost=false;
static volatile unsigned rxPeak=0;
static bool mounted=false,playing=false,have=false,gmInit=false,attached=false;
static uint8_t status=0x11;
static uint32_t pos=0,events=0,late=0,skipped=0;
static uint64_t startAt=0,lastRx=0,nextAttach=0,lastReport=0,readyAt=0;
static uint32_t hostBytes=0,handshakes=0,uartFaults=0;
static bool ready(){return mounted&&time_us_64()>=readyAt;}
static unsigned cleanup=80;
static bool gentleCleanup=false;
static bool terminateSysex=false;
static void drain(){
 auto*h=uart_get_hw(uart1);
 if(h->rsr&15){lost=true;h->rsr=0;}
 while(uart_is_readable(uart1)){
  uint32_t w=h->dr;unsigned n=(head+1)&M;
  if((w&0xf00)||n==tail){lost=true;continue;}
  rx[head]=uint8_t(w);head=n;
  const unsigned used=(n-tail)&M;if(used>rxPeak)rxPeak=used;
 }
}
static int readHost(){
 uint32_t i=save_and_disable_interrupts();drain();
 int b=-1;if(tail!=head&&!lost){b=rx[tail];tail=(tail+1)&M;}
 restore_interrupts(i);return b;
}
static void reply(uint8_t b){uart_putc_raw(uart1,char(b));}
static void resetMetrics(){
 timing={};clockTiming={};liveQueue.reset();liveOverflow=0;usbMaxUs=0;
 events=late=skipped=0;
 uint32_t irq=save_and_disable_interrupts();rxPeak=(head-tail)&M;restore_interrupts(irq);
}
static void stop(uint8_t s){
 const bool wasAlong=along.active();
 if(wasAlong){alongReport=true;along.clear();}
 alongConfigPos=0;alongSelecting=false;
 if(recorder.active){if(s==0x11&&recordClosing){recorder.finish();printf("RECORD SAVED IN RAM bytes=%u crc=%04x\n",recorder.used,unsigned(recorder.checksum));}else{recorder.invalidate();printf("RECORD ABORT state=%02x\n",unsigned(s));}}
 recordClosing=false;
 if(emtActive){emtActive=false;cleanup=0;gentleCleanup=false;emtReport("fault/stop");}
 if(oled.active){oled.reset();oledDiscard=true;}
 if(playing||live||duplex){
  cleanup=0;gentleCleanup=s==0x11&&!wasAlong;
  terminateSysex=terminateSysex||liveSysexOpen||(gmInit&&gmPart==1)||(have&&ev.status==0xf0&&pos>0);
  // A failed raw session must not reinterpret its remaining data as commands.
  if(live&&!liveClosing&&s!=0x11)liveDiscard=true;
 }
 if(clockStarted)clockStopPending=true;
 clockOut=clockStarted=false;
 if(duplex)printf("DUPLEX END state=%02x echo=%lu tx=%lu rejected=%lu inputPeak=%u dropped=%lu filtered=%lu\n",unsigned(s),(unsigned long)duplexEcho,(unsigned long)duplexTxCount,(unsigned long)duplexRejected,inputQueue.peak,(unsigned long)inputQueue.dropped,(unsigned long)inputQueue.filtered);
 if(monitor||duplex){inputReport=true;if(inFaults==0)inputEnd="session stopped";}
 monitor=duplex=false;duplexPolicy=ThruPolicy::Off;duplexTx.reset();duplexReplyPos=9;inputQueue.reset();
 reportPending=true;
 live=liveClosing=liveSysexOpen=false;liveMidi.reset();liveQueue.clear();
 playing=have=gmInit=false;gmPart=0;pos=0;upload.reset();status=s;
#ifdef MIDI_VISUAL
 activity.clear();
#endif
}
static void fault(){
 stop(0x15);mounted=false;cleanup=80;terminateSysex=false;clockStopPending=false;
 // Require physical disconnect or power-cycle after ambiguous transfer.
 nextAttach=UINT64_MAX;
 printf("USB fault: use synthesizer panic if needed; unplug/replug adapter\n");
}
static bool packet(uint8_t cin,uint8_t a,uint8_t b=0,uint8_t c=0){
 if(!ready()||!otg_sound_ready())return false;
 // All callers gate dispatch on the pacer. The USB transaction itself
 // is still blocking in the existing HCD; no additional pacing sleep.
 const uint64_t before=time_us_64();
 if(!pacer.ready(before))return false;
 if(!otg_send(cin,a,b,c,false)){fault();return false;}
 const uint64_t after=time_us_64(),elapsed=after-before;
 if(elapsed>usbMaxUs)usbMaxUs=elapsed;
 pacer.sent(after);
 return true;
}
// Accept complete, well-formed SysEx only; reject GM Off/GM2 mode changes
// in this GM1 player; do not send vendor-specific parameter writes.
static bool allowed(const Smf::Event&e){
 if(e.status!=0xf0||e.len<2||e.len>128||e.body[e.len-1]!=0xf7)return false;
 const uint8_t*p=e.body;
 for(uint32_t i=0;i+1<e.len;++i)if(p[i]&128)return false;
 return (e.len==5&&p[0]==0x7e&&p[2]==9&&p[3]==1)
 ||(e.len==7&&p[0]==0x7f&&p[2]==4&&(p[3]==1||p[3]==3));
}
static bool alongSend(){
 const MidiPacket* q=liveQueue.front();if(!q)return false;
 const MidiPacket e=*q;const uint64_t dispatch=time_us_64();
 if(packet(e.cin,e.a,e.b,e.c)){
  alongTiming.observe(e.due,dispatch);liveQueue.pop();alongTurn=false;
#ifdef MIDI_VISUAL
  activity.observe(e.a,e.b,e.c);
#endif
 }
 return true;
}
static void playback(){
 if(!ready())return;
 if(!pacer.ready(time_us_64()))return;
 if(terminateSysex){if(packet(5,0xf7))terminateSysex=false;return;}
 if(clockStopPending){if(packet(0xf,0xfc))clockStopPending=false;return;}
 if(cleanup<80){
  static const uint8_t cc[]={120,64,66,67,123};
  if(gentleCleanup&&cleanup%5==0){++cleanup;return;}
  if(packet(0xb,uint8_t(0xb0|cleanup/5),cc[cleanup%5],0))++cleanup;
  return;
 }
 if(live||duplex){
  if(const MidiPacket* queued=liveQueue.front()){
   const MidiPacket e=*queued;
   const uint64_t dispatch=time_us_64();
   if(packet(e.cin,e.a,e.b,e.c)){
    timing.observe(e.due,dispatch);++events;
    late=uint32_t(timing.over10ms);
    liveQueue.pop();
    if(recorder.active&&!recorder.event(e)){stop(0x15);return;}
    if(e.cin==4&&e.a==0xf0)liveSysexOpen=true;
    if(e.cin>=5&&e.cin<=7)liveSysexOpen=false;
    if(e.cin>=8&&e.cin<=14){
#ifdef MIDI_VISUAL
     activity.observe(e.a,e.b,e.c);
#endif
    }
   }
   return;
  }
  if(liveClosing||recordClosing)stop(0x11);
  return;
 }
 if(!playing)return;
 if(gmInit){
  if(gmPart==0){if(packet(4,0xf0,0x7e,0x7f))gmPart=1;}
  else if(packet(7,9,1,0xf7)){gmPart=0;gmInit=false;startAt=time_us_64()+100000;}
  return;
 }
 if(along.active()){
  if(alongSetup<5){
   if(time_us_64()<startAt)return;
   const auto m=along.setup(alongSetup,time_us_64());
   if(packet(m.cin,m.a,m.b,m.c)){++alongSetup;if(alongSetup==5)startAt=time_us_64()+10000;}
   return;
  }
  // Alternate ready live and backing slots under contention; use otherwise idle slots.
  if(alongTurn&&alongSend())return;
  alongTurn=true;
 }
 if(clockOut&&!clockStarted){
  if(time_us_64()<startAt)return;
  if(packet(0xf,0xfa)){clockStarted=true;startAt=time_us_64()+2000;}
  return;
 }
 if(!have){
  int r=smf.next(ev);
  if(r<=0){stop(r==0?0x11:0x15);return;}
  have=true;pos=0;++events;
  if(!BeatClock::scale(ev.tick,eventGrid)){stop(0x15);return;}
 }
 // Merge musical clock grid and file events before advancing tempo.
 // At equal ticks clock wins; tempo changes affect subsequent intervals.
 if(clockOut&&beatClock.beforeOrAt(eventGrid)){
  if(!timeline.advance(beatClock.next)){stop(0x15);return;}
  const uint64_t now=time_us_64();
  if(now<startAt||now-startAt<timeline.us)return;
  if(packet(0xf,0xf8)){
   clockTiming.observe(timeline.us,now-startAt);
   if(!beatClock.consume())stop(0x15);
  }
  return;
 }
 if(!timeline.advance(eventGrid)){stop(0x15);return;}
 uint64_t now=time_us_64();
 if(now<startAt||now-startAt<timeline.us){if(along.active())alongSend();return;}
 if(ev.status==0xff){
  if(ev.meta==0x51)timeline.tempo=Smf::be(ev.body,3);
  have=false;return;
 }
 if(along.active()&&!along.backing(ev.status)){++skipped;have=false;return;}
 if(ev.status<0xf0){
  const uint64_t dispatch=time_us_64();
  if(packet(ev.status>>4,ev.status,ev.a,ev.n==2?ev.b:0)){
   #ifdef MIDI_VISUAL
   activity.observe(ev.status,ev.a,ev.n==2?ev.b:0);
#endif
   timing.observe(timeline.us,dispatch-startAt);late=uint32_t(timing.over10ms);
   have=false;
  }return;
 }
 if(!allowed(ev)){++skipped;have=false;return;}
 unsigned total=1+ev.len,left=total-pos,n=left>3?3:left;
 uint8_t p[3]={};
 for(unsigned i=0;i<n;++i){unsigned j=pos+i;p[i]=j?ev.body[j-1]:0xf0;}
 if(packet(left>3?4:uint8_t(4+n),p[0],p[1],p[2])){
  pos+=n;
  if(pos==total){if(ev.len==5&&ev.body[0]==0x7e&&ev.body[2]==9){startAt+=100000;
#ifdef MIDI_VISUAL
   activity.clear();
#endif
  }have=false;pos=0;}
 }
}
// Pace only diagnostic multi-byte replies, not the legacy upload/playback path.
// At 19200 8N1 a character is ~521 us; give the Model III UART time to drain.
static void inputReply(const uint8_t* frame,unsigned n){
 for(unsigned i=0;i<n;++i){reply(frame[i]);++inReplyBytes;if(i+1<n)sleep_us(1500);}
 ++inReplies;
}
static void alongInput(){
 if(!along.active()||!playing||!ready())return;
 const uint64_t now=time_us_64();if(now<alongPollAt)return;alongPollAt=now+2000;
 uint8_t data[64];uint16_t n=0;const int rc=otg_receive(data,&n);
 if(rc<0||n%4){fault();return;}
 // Drain stale input during GM reset/patch setup; performer starts after READY.
 if(gmInit||alongSetup<5)return;
 const uint64_t stamp=time_us_64();
 for(unsigned i=0;i<n;i+=4){
  MidiPacket m;
  if(!along.route(data+i,stamp,m)){++alongFiltered;continue;}
  if(!liveQueue.push(m)){++liveOverflow;stop(0x15);return;}
 }
}
static void inputPoll(){
 if((!monitor&&!duplex)||!ready()||recordClosing)return;
 const uint64_t now=time_us_64();
 if(now<nextInputPoll)return;
 nextInputPoll=now+2000;
 uint8_t data[64];uint16_t n=0;
 ++inPolls;
 const int r=otg_receive(data,&n);
 if(r<0){++inFaults;inputEnd="USB fault";inputReport=true;fault();return;}
 if(r==0)++inNaks;
 if(r>0){++inPackets;inBytes+=n;const uint64_t stamp=time_us_64();if(!recorder.active)inputQueue.ingest(data,n,uint32_t(stamp-inputEpoch));
  if(duplex&&duplexPolicy!=ThruPolicy::Off&&n%4==0){for(unsigned i=0;i<n;i+=4){
   MidiPacket out[3];unsigned count=thruPackets(duplexPolicy,data+i,stamp,out);
   if(!count)continue;
   if(!queueThru(liveQueue,out,count)){++liveOverflow;stop(0x15);return;}++duplexEcho;
  }}
 }
}
static void inputResponse(bool available){
 uint8_t frame[9]={};
 if(available)inputQueue.response(frame);else frame[0]=0x15;
 inputReply(frame,sizeof frame);
}
static bool oledSend(uint8_t cable,const uint8_t*data,unsigned n){
 uint8_t wire[64];const unsigned count=oled_packetize(cable,data,n,wire);
 if(!count)return false;
 printf("OLED TX cable=%u:",unsigned(cable));
 for(unsigned i=0;i<n;++i)printf(" %02x",unsigned(data[i]));
 printf("\n");
 return otg_send_batch(cable,wire,count);
}
static void finishOled(){
 const uint8_t op=oled.data[0],cable=oled.data[1];
 if(!oled.valid()||!ready()||!otg_is_minilab()||!otg_set_route(op,cable)){
  oled.reset();reply(0x15);return;
 }
 if(op==5||op==6){oled.reset();reply(6);return;}
 uint8_t data[52];unsigned n=oled.sysex(data);oled.reset();
 // Idle-only, reproduce the Windows-verified sequence. No synth traffic.
 bool ok=n!=0;
 if(ok&&op==4){
  ok=oledSend(cable,oled_identity,sizeof oled_identity);
  if(ok)sleep_ms(500);
 }
 if(ok)ok=oledSend(cable,data,n);
 if(ok&&op==4){
  sleep_ms(500);
  ok=oledSend(cable,oled_program,sizeof oled_program);
 }
 if(!ok){fault();reply(0x15);return;}
 reply(6);
}
struct EmtOut {
 uint8_t sound,display;
 bool midi(uint8_t cin,uint8_t a,uint8_t b,uint8_t c){return otg_send_cable(sound,cin,a,b,c,false);}
 bool sysex(uint8_t route,const uint8_t*data,unsigned n){
  uint8_t wire[64];unsigned count=oled_packetize(route,data,n,wire);
  return count&&otg_send_batch_ex(route,wire,count,false);
 }
 bool variator(uint8_t code){const uint8_t msg[]={0xf0,0x43,0x73,0x11,0x11,code,0xf7};return sysex(sound,msg,sizeof msg);}
 bool screen(){
  OledRequest r;r.start();r.data[0]=0;r.data[1]=display;
  for(unsigned i=3;i<35;++i)r.data[i]=32;
  for(unsigned i=0;i<10&&emt.line1[i];++i)r.data[3+i]=uint8_t(emt.line1[i]);
  for(unsigned i=0;i<16&&emt.line2[i];++i)r.data[19+i]=uint8_t(emt.line2[i]);
  uint16_t c=OledRequest::crc(r.data,35);r.data[35]=c>>8;r.data[36]=c;r.used=37;
  uint8_t data[52];unsigned n=r.sysex(data);return n&&sysex(display,data,n);
 }
 bool led(unsigned i){
  uint8_t rgb[3];emt.padColor(i,rgb);
  if(!std::memcmp(rgb,emtLedCache[i],3))return true;
  const uint8_t msg[]={0xf0,0,0x20,0x6b,0x7f,0x42,2,2,0x16,uint8_t(i<8?52+i:68+i-8),rgb[0],rgb[1],rgb[2],0xf7};
  if(!sysex(display,msg,sizeof msg))return false;
  std::memcpy(emtLedCache[i],rgb,3);++emtMetrics.leds;return true;
 }
};
static EmtOut emtOut(){uint8_t r[5];otg_routes(r);return {r[2],r[3]};}
static bool startEmt(bool thru){
 uint8_t r[5];otg_routes(r);
 if(!ready()||!otg_is_minilab()||cleanup<80||terminateSysex||clockStopPending){
  printf("EMT START REJECT not ready or busy\n");return false;
 }
 const bool configured=r[2]==1&&r[3]==0&&r[4]==0&&otg_has_input()&&otg_sound_ready();
 if(!configured){
  if(!otg_emt_auto_routes()){
   printf("EMT START REJECT routes in=%u out=%u sound=%02x oled=%02x input=%02x\n",r[0],r[1],r[2],r[3],r[4]);return false;
  }
  // Same verified handshake as MIDIOLED I 0. No Yamaha data until setup succeeds.
  const uint8_t connect[]={0xf0,0,0x20,0x6b,0x7f,0x42,2,0,0x40,0x6a,0x21,0xf7};
  if(!oledSend(0,oled_identity,sizeof oled_identity)){fault();return false;}
  sleep_ms(500);
  if(!oledSend(0,connect,sizeof connect)){fault();return false;}
  sleep_ms(500);
  if(!oledSend(0,oled_program,sizeof oled_program)){fault();return false;}
 }
 auto out=emtOut();if(!emt.start(out,thru)){fault();return false;}
 emtMetrics={};emtMetrics.started=time_us_64();
 emtActive=true;lastRx=time_us_64();emtNextPoll=emtNextFeedback=emtHomeAt=0;emtLed=0;
 std::memset(emtLedCache,255,sizeof emtLedCache);emtLastLine1=emtLastLine2=nullptr;
 printf("EMT PROFILE START thru=%u routes=01/00/00 auto=%u\n",unsigned(thru),unsigned(!configured));return true;
}
static bool endEmt(const char* reason="closed"){
 emtActive=false;auto out=emtOut();
 const bool ok=ready()&&emt.panic(out);
 emtReport(ok?reason:"cleanup fault");
 if(!ok){fault();return false;}
 return true;
}
static void emtPoll(){
 if(!emtActive||!ready())return;
 uint64_t now=time_us_64();if(now<emtNextPoll)return;emtNextPoll=now+1000;
 const uint64_t begin=now;
 if(emtMetrics.lastPoll){uint64_t gap=now-emtMetrics.lastPoll;if(gap>emtMetrics.maxGap)emtMetrics.maxGap=gap;}
 emtMetrics.lastPoll=now;++emtMetrics.polls;
 uint8_t data[64];uint16_t n=0;int rc=otg_receive(data,&n);
 if(rc<0||n%4){fault();return;}
 if(rc==0)++emtMetrics.naks;else ++emtMetrics.packets;
 auto out=emtOut();
 for(unsigned i=0;i<n;i+=4){
  const uint8_t cin=data[i]&15;++emtMetrics.events;
  if(cin==8||cin==9)++emtMetrics.notes;else if(cin==11)++emtMetrics.cc;
  if(!emt.event(out,cin,data[i+1],data[i+2],data[i+3])){fault();return;}
 }
 now=time_us_64();if(now-begin>emtMetrics.maxPass)emtMetrics.maxPass=now-begin;
 if(emt.colors){emtLed=0;emt.colors=false;}
 if(now<emtNextFeedback)return;
 // Prefer musical traffic. Feedback waits for a quiet poll.
 if(n)return;
 if(emtHomeAt&&now>=emtHomeAt&&!emt.dirty){emt.home();emtHomeAt=0;}
 if(emt.dirty){
  const bool same=emtLastLine1&&emtLastLine2&&!std::strcmp(emtLastLine1,emt.line1)&&!std::strcmp(emtLastLine2,emt.line2);
  if(!same){if(!out.screen()){fault();return;}++emtMetrics.frames;emtLastLine1=emt.line1;emtLastLine2=emt.line2;}
  emt.dirty=false;emtHomeAt=emt.homePage?0:now+1500000;emtNextFeedback=now+100000;
 }else if(emtLed<16){if(!out.led(emtLed++)){fault();return;}emtNextFeedback=now+20000;}
}

static void duplexReplyService(){
 if(duplexReplyPos==9||time_us_64()<duplexReplyAt)return;
 reply(duplexFrame[duplexReplyPos++]);++inReplyBytes;
 duplexReplyAt=time_us_64()+1500;
 if(duplexReplyPos==9)++inReplies;
}
static void duplexCloseService(){
 if(!duplexClosePending||recordClosing)return;
 // A USB fault marks mounted=false and terminates cleanup; never ACK that as success.
 if(mounted&&(cleanup<80||terminateSysex||clockStopPending))return;
 const bool ok=ready()&&cleanup==80&&status==0x11&&!terminateSysex&&!clockStopPending;
 duplexClosePending=false;
 reply(ok?6:0x15);
 printf("DUPLEX CLOSE %s cleanup=%u state=%02x\n",ok?"ACK":"FAIL",cleanup,unsigned(status));
}
static bool openDuplex(ThruPolicy policy){
 if(!ready()||!otg_has_input()||!otg_sound_ready()||cleanup<80||terminateSysex||clockStopPending){
  printf("DUPLEX OPEN REJECT ready=%u in=%u out=%u cleanup=%u sysex=%u clock=%u state=%02x\n",
    unsigned(ready()),unsigned(otg_has_input()),unsigned(otg_sound_ready()),cleanup,unsigned(terminateSysex),unsigned(clockStopPending),unsigned(status));
  return false;
 }
 resetMetrics();inputQueue.reset();duplexTx.reset();duplexReplyPos=9;
 inPolls=inNaks=inPackets=inBytes=inFaults=inReplies=inReplyBytes=0;
 duplexEcho=duplexRejected=duplexTxCount=0;inputReport=false;inputEnd="duplex";
 inputEpoch=nextInputPoll=time_us_64();duplex=true;duplexPolicy=policy;status=0x10;lastRx=inputEpoch;
 printf("DUPLEX START policy=%u (0=monitor 1=transparent 2=GM1)\n",unsigned(policy));return true;
}
#ifdef MIDI_VISUAL
static void rangeReplyService(){
 if(rangePos==17||time_us_64()<rangeAt||!uart_is_writable(uart1))return;
 // Send at most one byte per scheduler pass, after playback; never sleep.
 reply(rangeFrame[rangePos++]);rangeAt=time_us_64()+1500;
}
#endif
static bool startSmf(unsigned size,bool clock){
 if(!ready()||!otg_sound_ready()||cleanup!=80||terminateSysex||clockStopPending||!smf.validate(arena,size))return false;
 timeline={};timeline.ppqn=uint32_t(smf.ppqn)*24;resetMetrics();pos=0;gmPart=0;
 clockOut=clock;clockStarted=false;beatClock.begin(smf.ppqn);
 have=false;playing=gmInit=true;status=0x10;lastRx=time_us_64();
#ifdef MIDI_VISUAL
 activity.clear();
#endif
 return true;
}
static void hostByte(uint8_t b){
 lastRx=time_us_64();++hostBytes;
 #ifdef MIDI_VISUAL
 if(rangePos!=17)return; // one outstanding fixed-length reply; never interleave
 #endif
 if(duplexClosePending)return; // host must await terminal close response
 if(duplex){
  if(duplexReplyPos!=9){++duplexRejected;return;} // stop-and-wait, no interleaved replies
  if(recorder.active){
   if(b==0x6c)reply(6);
   else if(b==0x69){duplexClosePending=true;recordClosing=true;}
   else reply(0x15);
   return;
  }
  if(duplexTx.active){
   if(duplexTx.byte(b)){
    const bool valid=duplexTx.valid();
    if(!valid){++duplexRejected;duplexTx.reset();reply(0x16);return;}
    const bool queued=liveQueue.push(duplexTx.packet(time_us_64()));duplexTx.reset();
    if(queued){++duplexTxCount;reply(6);}else{++duplexRejected;reply(0x15);}
   }return;
  }
  if(b==0x67){inputQueue.response(duplexFrame);duplexReplyPos=0;duplexReplyAt=time_us_64();}
  else if(b==0x68){duplexTx.start();reply(6);}
  else if(b==0x69||b==0x18){duplexClosePending=true;stop(0x11);}
  else reply(0x15);
  return;
 }
 if(emtActive){if(b==0x62||b==0x18){reply(endEmt()?6:0x15);}else if(b==0x63){++emtMetrics.beats;reply(6);}else reply(0x15);return;}
 if(oledDiscard)return;
 if(oled.active){if(oled.byte(b))finishOled();return;}
 if(liveDiscard){if(b==0xf4)liveDiscard=false;return;}
 if(live){
  if(b==0xf4){liveClosing=true;return;}
  if(liveClosing||!ready())return;
  if(!liveMidi.byte(b,[](uint8_t cin,uint8_t a,uint8_t x,uint8_t y){
   return liveQueue.push({cin,a,x,y,time_us_64()});
  })){
   ++liveOverflow;stop(0x15); // overflow is fatal, never silently overwrite notes
  }
  return;
 }
 if(monitor){
  if(b==0x5b)inputResponse(true);
  else if(b==0x5c||b==0x18){monitor=false;inputEnd="closed";inputReport=true;inputQueue.reset();reply(6);}
  else reply(0x15);
  return;
 }
 if(!playing&&upload.phase==Upload::Idle&&b==0x58){
  if(!otg_sound_ready()){liveDiscard=true;status=0x15;return;}
  // Accept new events into the queue; service outstanding cleanup first.
  resetMetrics();liveMidi.reset();live=true;liveClosing=false;
  status=ready()?0x10:0x15;lastRx=time_us_64();return;
 }
#ifdef MIDI_VISUAL
 if(b==0x70&&!playing&&upload.phase==Upload::Idle){reply(0x70);return;}
 if(b==0x71&&(playing||upload.phase==Upload::Idle)){
  uint8_t bands[16]={};if(playing)activity.ranges(bands);
  rangeFrame[0]=status;std::memcpy(rangeFrame+1,bands,16);
  rangePos=0;rangeAt=time_us_64();return;
 }
 if(b==0x57&&(playing||upload.phase==Upload::Idle)){
  uint8_t frame[32];activity.snapshot(frame);reply(status);
  for(uint8_t v:frame)reply(v);
  return;
 }
 if(b==0x56&&!playing&&upload.phase==Upload::Idle){reply(0x56);return;}
#endif
 if(playing){
  if(b==0x18){stop(0x12);reply(status);}
  else if(b==0x3f)reply(status);
  return;
 }
 // Config is accepted only after complete CRC-checked upload.
 if(upload.phase==Upload::Ready&&alongConfigPos){
  alongConfig[alongConfigPos-1]=b;
  if(++alongConfigPos!=6)return;
  alongConfigPos=0;alongSelecting=false;uint16_t crc=0xffff;for(unsigned i=0;i<3;++i)crc=crc16(crc,alongConfig[i]);
  const bool ok=crc==(uint16_t(alongConfig[3])<<8|alongConfig[4])&&otg_has_input()&&
   PlayAlong::channelMask(arena,upload.size,alongMask)&&along.configure(alongMask,alongConfig[0],alongConfig[1],alongConfig[2]);
  if(!ok||!startSmf(upload.size,false)){along.clear();upload.reset();reply(0x15);return;}
  alongTiming={};alongReport=false;alongTurn=true;alongSetup=0;alongPollAt=0;alongFiltered=0;
  reply(0x10);return;
 }
 if(upload.phase==Upload::Ready&&b==0x85){
  alongSelecting=true;
  uint16_t mask=0;const bool ok=PlayAlong::channelMask(arena,upload.size,mask);
  uint8_t frame[3]={uint8_t(ok?6:0x15),uint8_t(mask),uint8_t(mask>>8)};
  inputReply(frame,sizeof frame);return;
 }
 if(upload.phase==Upload::Ready&&b==0x86){alongConfigPos=1;reply(6);return;}
 if(upload.phase==Upload::Ready&&b==0x73){
  const bool ok=scoreEditor.begin(arena,upload.size);upload.reset();reply(ok?6:0x15);return;
 }
 if(upload.phase==Upload::Idle){
  if(b==0x84){reply(0x84);return;}
  if(b==0x72){reply(0x72);return;}
  if(b==0x7e){reply(scoreEditor.active()&&smf.validate(arena,scoreEditor.size)?6:0x15);return;}
  if(b==0x7f){reply(scoreEditor.active()&&startSmf(scoreEditor.size,false)?0x10:0x15);return;}
  if(b==0x80){reply(scoreEditor.active()&&recorder.adopt(scoreEditor.size)?6:0x15);return;}
  if(b==0x81){reply(0x81);return;}
  if(b==0x82){uint8_t frame[14];scoreEditor.previous(frame);inputReply(frame,sizeof frame);return;}
  if(b==0x83){uint8_t frame[14];scoreEditor.bottom(frame);inputReply(frame,sizeof frame);return;}
  if(b==0x74){uint8_t frame[14];scoreEditor.next(frame);inputReply(frame,sizeof frame);return;}
  if(b==0x75){reply(scoreEditor.rewind()?6:0x15);return;}
  if(b==0x76||b==0x77){bool ok=scoreEditor.transpose(b==0x76?1:-1);if(ok)recorder.invalidate();reply(ok?6:0x15);return;}
  if(b==0x78||b==0x79){bool ok=scoreEditor.program(b==0x78?1:-1);if(ok)recorder.invalidate();reply(ok?6:0x15);return;}
  if(b==0x7a){const bool ok=scoreEditor.active()&&recorder.adopt(scoreEditor.size);if(ok)scoreEditor.discard();reply(ok?6:0x15);return;}
  if(b==0x7b){scoreEditor.discard();reply(6);return;}
  if(b==0x7c||b==0x7d){bool ok=scoreEditor.velocity(b==0x7c?8:-8);if(ok)recorder.invalidate();reply(ok?6:0x15);return;}
  if(b==0x6f){reply(0x6f);return;}
  if(b==0x6b){const bool ok=openDuplex(ThruPolicy::GM1);if(ok){scoreEditor.discard();recorder.start(inputEpoch);recordClosing=false;printf("RECORD START GM1\n");}reply(ok?6:0x15);return;}
  if(b==0x6d){uint8_t frame[4];recorder.info(frame);inputReply(frame,sizeof frame);return;}
  if(b==0x6e){uint8_t frame[16];recorder.block(frame);inputReply(frame,sizeof frame);return;}
  if(b==0x64){reply(0x64);return;}
  if(b==0x65||b==0x66||b==0x6a){reply(openDuplex(b==0x65?ThruPolicy::Off:b==0x66?ThruPolicy::Transparent:ThruPolicy::GM1)?6:0x15);return;}
  if(b==0x67||b==0x68){reply(0x15);return;}
  if(b==0x69){reply(6);return;}
  if(b==0x60||b==0x61){reply(startEmt(b==0x61)?6:0x15);return;}
  if(b==0x62){reply(6);return;}
  if(b==0x63){reply(0x15);return;}
  if(b==0x5e){
   uint8_t frame[8]={0x5e,1,0,0,0,255,255,255};
   if(ready()&&otg_is_minilab()){frame[2]=1;otg_routes(frame+3);}
   inputReply(frame,sizeof frame);return;
  }
  if(b==0x5f){
   if(!ready()||!otg_is_minilab()||cleanup<80||terminateSysex||clockStopPending){reply(0x15);return;}
   oled.start();reply(6);return;
  }
  if(b==0x5d){
   uint8_t frame[9]={0x5d,1,0};
   if(mounted){
    frame[2]=1;
    if(ready()&&cleanup==80&&!terminateSysex&&!clockStopPending)frame[2]|=2;
    if(otg_has_input())frame[2]|=4;
    otg_device_info(frame+3);
   }
   inputReply(frame,sizeof frame);
   return;
  }
  if(b==0x59){reply(0x59);return;} // explicit capability probe, single reply
  if(b==0x5a){
   if(!ready()||cleanup<80||terminateSysex||clockStopPending||!otg_has_input()){reply(0x15);return;}
   inputQueue.reset();inPolls=inNaks=inPackets=inBytes=inFaults=inReplies=inReplyBytes=0;
   inputReport=false;inputEnd="open";inputEpoch=time_us_64();nextInputPoll=inputEpoch;monitor=true;reply(6);return;
  }
  if(b==0x5b){inputResponse(false);return;}
  if(b==0x5c){reply(6);return;}
  if(b==0x3f){reply(status);return;}
  if(b==0x18){reply(0x12);return;}
  if(b==0xa5){++handshakes;
   if(!ready()||!otg_sound_ready()||cleanup<80||terminateSysex||clockStopPending){reply(0x15);printf("UART1 A5 -> 15 (USB not ready)\n");return;}
   scoreEditor.discard();recorder.invalidate();
   printf("UART1 A5 -> 06 (upload handshake)\n");
  }
 }
 if(upload.phase==Upload::Ready&&(b==0x50||b==0x51)){
  if(!startSmf(upload.size,b==0x51)){upload.reset();status=0x15;}
  reply(status);return;
 }
 uint8_t r=upload.byte(b);if(upload.phase==Upload::Idle)alongSelecting=false;if(r)reply(r);
}
int main(){
 stdio_init_all();gpio_init(PICO_DEFAULT_LED_PIN);gpio_set_dir(PICO_DEFAULT_LED_PIN,GPIO_OUT);
 sleep_ms(1000);
 #ifdef MIDI_VISUAL
 printf("PICOOTGV v0.5.0-alpha.17 scheduler/clock/gm-record/range/composer/along baud=%u\n",unsigned(SERIAL_BAUD));
 activity.clear();
#else
 printf("PICOOTG v0.5.0-alpha.17 scheduler/clock/gm-record/range/composer/along baud=%u\n",unsigned(SERIAL_BAUD));
#endif
 uart_init(uart1,SERIAL_BAUD);gpio_set_function(4,GPIO_FUNC_UART);gpio_set_function(5,GPIO_FUNC_UART);
 uart_set_format(uart1,8,1,UART_PARITY_NONE);uart_set_hw_flow(uart1,false,false);uart_set_fifo_enabled(uart1,true);
 irq_set_exclusive_handler(UART1_IRQ,drain);irq_set_enabled(UART1_IRQ,true);uart_set_irq_enables(uart1,true,false);
 hcd_init();nextAttach=0;
 int lastSpeed=-1;
 printf("USB host initialized; waiting for full-speed device\n");
 for(;;){
  uint64_t now=time_us_64();
  const auto speed=hcd_port_speed();
  if(int(speed)!=lastSpeed){
   lastSpeed=int(speed);
   printf("USB port speed=%d SIE=%08lx\n",lastSpeed,(unsigned long)hcd_status_raw());
  }
  if(speed!=HCD_SPEED_FULL){
   if(mounted){stop(0x15);mounted=false;cleanup=80;terminateSysex=false;clockStopPending=false;}
   if(speed==HCD_SPEED_NONE){
    if(attached){attached=false;hcd_init();}
    nextAttach=0;
   }else if(!attached)nextAttach=0;
  }else if(!mounted&&!attached){
   // Match standalone test: wait from first full-speed detection, not last absence.
   if(!nextAttach){nextAttach=now+150000;printf("USB full-speed detected; settling 150ms\n");}
   else if(now>=nextAttach){
    attached=true;printf("USB resetting bus\n");hcd_bus_reset();mounted=otg_enumerate();
    if(mounted){status=0x11;cleanup=80;gentleCleanup=false;readyAt=time_us_64()+500000;pacer.reset();printf("USB configured; 500ms settle, no startup MIDI burst\n");}
    else{nextAttach=UINT64_MAX;printf("Enumeration failed; unplug/replug\n");}
   }
  }
  if(lost){++uartFaults;uint32_t i=save_and_disable_interrupts();tail=head;lost=false;restore_interrupts(i);printf("UART1 RX error/overrun; count=%lu\n",(unsigned long)uartFaults);stop(0x15);}
  for(unsigned i=0;i<32;++i){int b=readHost();if(b<0)break;hostByte(uint8_t(b));}
  now=time_us_64();
  if((playing||upload.phase!=Upload::Idle)&&now-lastRx>(alongSelecting&&!alongConfigPos&&!playing?60000000:3000000))stop(0x17);
  if(oled.active&&now-lastRx>3000000){oled.reset();oledDiscard=true;}
  if(oledDiscard&&now-lastRx>10000000)oledDiscard=false;
  if(liveDiscard&&now-lastRx>10000000)liveDiscard=false;
  if(live&&now-lastRx>10000000){stop(0x17);liveDiscard=false;}
  // One paced packet per pass; serial commands can run between transfers.
  // Closing an empty live session must also work without a mounted device.
  if(liveClosing&&!liveQueue.front()&&!ready())stop(0x11);
  playback();
#ifdef MIDI_VISUAL
  rangeReplyService();
#endif
  duplexCloseService();
  if(monitor&&time_us_64()-lastRx>10000000){monitor=false;inputEnd="host timeout";inputReport=true;inputQueue.reset();}
  if(duplex&&time_us_64()-lastRx>3000000)stop(0x17);
  alongInput();
  inputPoll();
  duplexReplyService();
  if(emtActive&&time_us_64()-lastRx>3000000)endEmt("host timeout");
  emtPoll();
  now=time_us_64();
  // UART0 diagnostic output can block. Defer periodic and stop logs until
  // idle, after note cleanup; never print a long status line during music.
  if(!playing&&!live&&!liveDiscard&&!monitor&&!duplex&&!emtActive&&upload.phase==Upload::Idle&&(cleanup==80||!ready())&&
     (reportPending||inputReport||now-lastReport>=2000000)){
   if(inputReport){
    printf("INPUT END=%s polls=%lu nak=%lu packets=%lu bytes=%lu faults=%lu replies=%lu replyBytes=%lu\n",inputEnd,(unsigned long)inPolls,(unsigned long)inNaks,(unsigned long)inPackets,(unsigned long)inBytes,(unsigned long)inFaults,(unsigned long)inReplies,(unsigned long)inReplyBytes);
    inputReport=false;
   }
   if(alongReport){printf("PLAY ALONG live=%llu late10ms=%llu maxUs=%llu filtered=%lu\n",(unsigned long long)alongTiming.samples,(unsigned long long)alongTiming.over10ms,(unsigned long long)alongTiming.maxUs,(unsigned long)alongFiltered);alongReport=false;}
   if(reportPending){
    const uint64_t p95=timing.p95UpperUs();
    printf("STOP %02x samples=%llu late10ms=%llu maxUs=%llu p95UpperUs=%llu usbMaxUs=%llu rxPeak=%u livePeak=%u liveOverflow=%lu bins=%llu,%llu,%llu,%llu,%llu\n",
     unsigned(status),(unsigned long long)timing.samples,(unsigned long long)timing.over10ms,
     (unsigned long long)timing.maxUs,(unsigned long long)p95,(unsigned long long)usbMaxUs,
     unsigned(rxPeak),unsigned(liveQueue.peak),(unsigned long)liveOverflow,
     (unsigned long long)timing.bins[0],(unsigned long long)timing.bins[1],
     (unsigned long long)timing.bins[2],(unsigned long long)timing.bins[3],(unsigned long long)timing.bins[4]);
    printf("CLOCK pulses=%llu maxUs=%llu late10ms=%llu\n",(unsigned long long)clockTiming.samples,(unsigned long long)clockTiming.maxUs,(unsigned long long)clockTiming.over10ms);
    reportPending=false;
   }
   lastReport=now;
   printf("USB=%u state=%02x used=%lu events=%lu late=%lu skipped=%lu packets=%lu errors=%lu cleanup=%u ready=%u uartRx=%lu handshakes=%lu uartFault=%lu speed=%d SIE=%08lx\n",unsigned(mounted),unsigned(status),(unsigned long)upload.used,(unsigned long)events,(unsigned long)late,(unsigned long)skipped,(unsigned long)otg_packets(),(unsigned long)otg_failures(),cleanup,unsigned(ready()),(unsigned long)hostBytes,(unsigned long)handshakes,(unsigned long)uartFaults,int(hcd_port_speed()),(unsigned long)hcd_status_raw());
  }
  gpio_put(PICO_DEFAULT_LED_PIN,ready()&&cleanup==80&&!clockStopPending&&!liveClosing&&!liveDiscard ? true : !attached && ((now/250000)&1));
 }
}
