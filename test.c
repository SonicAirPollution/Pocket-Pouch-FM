#define PLAT_HOST 1
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "app/app.h"
static uint32_t ms,keys,buttons,link=1,events[16384],nevents,incoming;
static int enc[NE],savedlen;
static uint8_t saved[4096];
static uint16_t screen[240*240];
uint32_t plat_ms(void){return ms;}
uint32_t plat_keys(void){return keys;}
uint32_t plat_buttons(void){return buttons;}
int32_t plat_enc(int n){int d=enc[n];enc[n]=0;return d;}
uint32_t plat_midi_out_link(void){return link;}
uint32_t plat_midi_out_room(uint32_t to){return 128;}
int plat_midi_in(uint32_t*p,int*port){if(!incoming)return 0;*p=incoming;incoming=0;*port=PORT_USB;return 1;}
void plat_midi_out(uint32_t p){assert(nevents<16384);events[nevents++]=p;}
int plat_store_load(uint32_t obj,void*dst,uint32_t max){if(!savedlen||savedlen>max)return -1;memcpy(dst,saved,savedlen);return savedlen;}
int plat_store_save(uint32_t obj,const void*src,uint32_t len){assert(len<=4096);memcpy(saved,src,len);savedlen=len;return 0;}
void plat_lights(uint32_t b,uint32_t k,uint32_t db,uint32_t dk,int g){}
void lcd_sync(void){}
void lcd_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t*p){assert(x+w<=240 && y+h<=240);for(int i=0;i<h;i++)memcpy(screen+(y+i)*240+x,p+i*w,2*w);}
#include "base/device/gfx.c"
#include "app/app.c"
static void key(int k,int on){if(on)keys|=1u<<k;else keys&=~(1u<<k);app_input_only();}
static void click(int b){buttons|=1u<<b;app_input_only();buttons&=~(1u<<b);app_input_only();}
static void knobtest(int e,int d){enc[e]=d;app_input_only();}
static int count(int st,int n,int v){int c=0;for(int i=0;i<nevents;i++)if(((events[i]>>8)&255)==st&&((events[i]>>16)&255)==n&&((events[i]>>24)&255)==v)c++;return c;}
static void shot(const char*name){ms+=65;app_frame();FILE*f=fopen(name,"wb");assert(f);fwrite(screen,2,240*240,f);fclose(f);}
static long long render_frames(int n){int32_t audio[512];long long sum=0;while(n){int k=n>256?256:n;app_render(audio,k,4096);for(int i=0;i<k*2;i++){int32_t x=audio[i];assert(x<8300000&&x>-8300000);sum+=x<0?-(long long)x:x;}n-=k;}return sum;}
static void remote(int st,int n,int v){incoming=9u|(st<<8)|(n<<16)|((uint32_t)v<<24);app_input_only();}
int main(void){
 app_init();assert(page==PADS&&s.bank==0&&s.channel==0);
 char label[4];for(int bank=0;bank<4;bank++)for(int j=0;j<16;j++){
 int n=16*bank+j;int expected=(3-j/4)*4+j%4+1;char ref[4];snprintf(ref,sizeof ref,"%c%d",'A'+bank,expected);
 koala_label(n,label);assert(!strcmp(label,ref));assert(koala_order(koala_order(n))==n);
 }
 assert(koala_delta(12,1)==13);assert(koala_delta(3,1)==28);assert(koala_delta(12,-1)==12);assert(koala_delta(51,1)==51);
 puts("PASS all 64 top-left Koala labels and reversible destination ordering");
 shot("pads.raw");
 for(int b=0;b<4;b++){assert(s.bank==b);for(int i=0;i<16;i++){key(wk[i],1);key(wk[i],0);assert(count(0x90,36+b*16+i,105)==1);assert(count(0x80,36+b*16+i,0)==1);}if(b<3)click(B_OCTUP);}
 key(wk[0],1);click(B_OCTDN);key(wk[0],0);assert(count(0x80,84,0)==2);
 click(B_EDIT);knobtest(EN_K1,7);assert(count(0xb0,20,7)==1);click(B_OCTUP);knobtest(EN_K4,10);assert(count(0xb0,27,10)==1);shot("mix.raw");
 click(B_FX);knobtest(EN_K2,9);assert(count(0xb0,41,9)==1);shot("fx.raw");
 click(B_PLAY);click(B_REC);assert(count(0xb0,80,127)==1&&count(0xb0,80,0)==1&&count(0xb0,81,127)==1&&count(0xb0,81,0)==1);
 click(B_SEQ);key(wk[0],1);key(wk[0],0);assert(s.steps[0]==1);key(bk[1],1);key(bk[1],0);key(wk[2],1);key(wk[2],0);assert(s.steps[1]==4);
 shot("seq.raw");nevents=0;click(B_PLAY);assert(play&&count(0x90,36,100)==1);ms+=64;app_input_only();assert(count(0x80,36,0)==1);ms+=62;app_input_only();ms+=125;app_input_only();assert(count(0x90,37,100)==1);click(B_PLAY);assert(!play&&count(0x80,37,0)==1);
 click(B_GLO);knobtest(EN_K1,2);assert(s.channel==2);knobtest(EN_K3,1);assert(s.clock==1);click(B_SAVE);assert(savedlen>0&&!dirty);app_init();assert(s.channel==2&&s.clock&&s.steps[0]==1&&s.steps[1]==4&&!play);
 click(B_SEQ);nevents=0;click(B_PLAY);for(int i=0;i<500;i++){ms++;app_input_only();}click(B_PLAY);assert(count(0xfa,0,0)==1&&count(0xfc,0,0)==1&&count(0xf8,0,0)==24);
 click(B_ARP);nevents=0;key(0,1);assert(count(0x92,53,105)==1);click(B_HOME);assert(count(0x82,53,0)==1);key(0,0);
 key(wk[0],1);link++;app_input_only();assert(!held[wk[0]]);key(wk[0],0);assert(!play);
 int32_t buf[8];for(int i=0;i<8;i++)buf[i]=1;app_render(buf,4,0);for(int i=0;i<8;i++)assert(buf[i]==0);
 /* The synth is deliberately on a separate channel, with no MIDI echo. */
 app_init();nevents=0;assert(s.qchan==1);remote(0x90,60,100);assert(render_frames(4410)==0);
 remote(0x91,60,100);assert(render_frames(4410)>1000000&&qactive==1&&nevents==0);
 remote(0x81,60,0);render_frames(44100*7);assert(qactive==0&&render_frames(4410)==0);
 click(B_SEL);assert(page==QOSC);key(0,1);assert(render_frames(4410)>1000000);shot("osc.raw");key(0,0);render_frames(44100*7);assert(!qactive);
 for(int i=0;i<6;i++){s.q=qfactory(i);qpublish(s.q,s.bpm);qpanic();render_frames(256);for(int j=0;j<8;j++)qevent(48+j*2,100);long long sum=render_frames(44100);assert(sum>1000000&&qactive==(s.q.mono?1:8));for(int j=0;j<8;j++)qevent(48+j*2,0);render_frames(44100*8);assert(!qactive);printf("PASS synth patch %d poly/mono, bounded render, complete release\n",i);}
 s.q=qfactory(0);qpublish(s.q,s.bpm);qpanic();render_frames(256);qevent(60,100);render_frames(256);qevent(67,100);render_frames(256);assert(qv[0].note==67);qevent(67,0);render_frames(256);assert(qv[0].note==60);qevent(60,0);render_frames(44100*7);assert(!qactive);
 click(B_EDIT);assert(page==QFILTER);shot("filter.raw");click(B_ENV);assert(page==QAMP);shot("amp.raw");click(B_ENV);assert(page==QMOD);click(B_ENV);assert(page==QMODCTRL);click(B_LFO);assert(page==QLFO);shot("lfo.raw");
 s.q=qfactory(5);qpublish(s.q,s.bpm);s.q.cut=50;qpublish(s.q,s.bpm);click(B_SAVE);app_init();assert(s.q.cut==50&&s.qchan==1);
 puts("PASS synth receive channel filtering, local keyboard, all six original patches, 8 voices, mono last-note priority, envelope release, pages and patch saving");
 puts("PASS 64 pads, bank-safe release, absolute CC macros, transport learn, local step timing and note-off, saved channel and pattern, 24 PPQN, chromatic key release, reconnect and silent audio");
 return 0;
}

