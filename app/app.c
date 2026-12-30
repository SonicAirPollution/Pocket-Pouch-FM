
/* SPDX-License-Identifier: MPL-2.0
 * Pocket Pouch: independent Koala MIDI companion, SonicAirPollution - Polka.
 * No Koala assets/protocol internals; standard USB MIDI only. */
#include "app.h"
#include "qengine.h"
#define BG RGB(29,24,34)
#define TILE RGB(65,49,73)
#define MINT RGB(255,116,132)
#define GOLD RGB(255,202,113)
#define SNOW RGB(250,239,237)
#define DIM RGB(170,151,175)
#define RED RGB(238,100,109)
enum {PADS,SEQ,MIX,FX,KEYS,SETUP,QOSC,QFILTER,QAMP,QMOD,QMODCTRL,QLFO,QPRESET,NP};
static const uint8_t wk[16]=PLAT_WHITE_KEYS,bk[11]=PLAT_BLACK_KEYS;
static const uint16_t bankcol[4]={RGB(250,144,158),RGB(255,193,113),RGB(149,194,249),RGB(195,158,239)};
static const char*const names[NP]={"PADS","STEP SEQUENCER","MIX MACROS","PERFORM FX","CHROMATIC KEYS","SETUP","SYNTH OSC","SYNTH FILTER","AMP ENVELOPE","MOD ENVELOPE","MOD ROUTING","SYNTH LFO","SYNTH PRESETS"};
typedef struct {uint32_t magic;uint8_t channel,velocity,bank,octave,bpm,length,clock,macrobank;
 uint8_t pad[8],vel[8],mute[8],macro[2][4][4];uint16_t steps[8];uint8_t qchan,preset;QPatch q;} Settings;
static Settings s;
static uint8_t held[27],synthkey[27],seqheld[8],refs[128],page,tr,play,step,dirty,ccheld[2];
static uint32_t oldk,oldb,linkid,paint,nextstep,offat,clocklast,clockphase,stepfrac;
static uint8_t gated,mod;
static char msgbuf[40];static uint32_t msgend;
static void say(const char*x){int i=0;while(i<39&&x[i]){msgbuf[i]=x[i];i++;}msgbuf[i]=0;msgend=plat_ms()+1400;}
void app_say(const char*a,const char*b){(void)b;say(a?a:"");}
static void pkt(int cin,int st,int a,int b){plat_midi_out((uint32_t)cin|((uint32_t)st<<8)|((uint32_t)a<<16)|((uint32_t)b<<24));}
static void cc(int c,int v){pkt(11,0xb0+s.channel,c,v);}
static void rt(int st){pkt(15,st,0,0);}
static int on(int n,int v){if(n<0||n>127||!plat_midi_out_room(TO_USB))return 0;if(!refs[n])pkt(9,0x90+s.channel,n,v);refs[n]++;return 1;}
static void off(int n){if(n>=0&&n<128&&refs[n]){refs[n]--;if(!refs[n])pkt(8,0x80+s.channel,n,0);}}
static void seqoff(void){for(int i=0;i<8;i++){if(seqheld[i])off(seqheld[i]-1);seqheld[i]=0;}gated=0;}
static void keyoff(void){for(int i=0;i<27;i++){if(held[i])off(held[i]-1);held[i]=0;if(synthkey[i])qevent(synthkey[i]-1,0);synthkey[i]=0;}}
static void controls_off(void){for(int i=0;i<2;i++)if(ccheld[i]){cc(80+i,0);ccheld[i]=0;}}
static void stop(void){seqoff();if(play&&s.clock)rt(0xfc);play=0;}
void app_panic(void){stop();keyoff();controls_off();cc(123,0);qpanic();}
static void defaults(void){s=(Settings){0};s.magic=0x504f5532u;s.qchan=1;s.preset=5;s.q=qfactory(5);s.velocity=105;s.bpm=120;s.length=16;s.octave=2;
 for(int i=0;i<8;i++){s.pad[i]=i;s.vel[i]=100;}for(int p=0;p<2;p++)for(int b=0;b<4;b++)for(int i=0;i<4;i++)s.macro[p][b][i]=0;}
static int valid(void){if(s.magic!=0x504f5532u||s.qchan>15||s.preset>5||!qvalid(&s.q)||s.channel>15||!s.velocity||s.velocity>127||s.bank>3||s.octave>4||s.bpm<40||s.bpm>240||!s.length||s.length>16||s.clock>1||s.macrobank>3)return 0;
 for(int i=0;i<8;i++)if(s.pad[i]>63||!s.vel[i]||s.vel[i]>127||s.mute[i]>1)return 0;
 for(int p=0;p<2;p++)for(int b=0;b<4;b++)for(int i=0;i<4;i++)if(s.macro[p][b][i]>127)return 0;return 1;}
void app_init(void){if(plat_store_load(OBJ_SETTINGS,&s,sizeof s)!=(int)sizeof s||!valid())defaults();
 for(int i=0;i<128;i++)refs[i]=0;for(int i=0;i<27;i++){held[i]=0;synthkey[i]=0;}for(int i=0;i<8;i++)seqheld[i]=0;
 page=PADS;tr=play=step=dirty=gated=0;ccheld[0]=ccheld[1]=0;oldk=plat_keys();oldb=plat_buttons();linkid=plat_midi_out_link();paint=0;msgend=0;mod=0;qinit(s.q);qpublish(s.q,s.bpm);}
void app_host_reboot(void){app_init();}
void app_render(int32_t*lr,uint32_t n,uint32_t gain){qrender(lr,n,gain);}
static void start(void){step=0;play=1;nextstep=clocklast=plat_ms();clockphase=stepfrac=0;if(s.clock)rt(0xfa);}
static void tick(uint32_t now){if(!play)return;
 unsigned dt=now-clocklast;clocklast=now;
 if(s.clock){if(dt>100)dt=0;clockphase+=dt*s.bpm*24u;while(clockphase>=60000u){rt(0xf8);clockphase-=60000u;}}
 if(gated&&(int32_t)(now-offat)>=0)seqoff();
 if((int32_t)(now-nextstep)>=0){unsigned dur=15000u/s.bpm;stepfrac+=15000u%s.bpm;if(stepfrac>=s.bpm){dur++;stepfrac-=s.bpm;}seqoff();
  for(int i=0;i<8;i++)if(!s.mute[i]&&(s.steps[i]&(1u<<step))&&plat_midi_out_room(TO_USB)>16&&on(36+s.pad[i],s.vel[i]))seqheld[i]=37+s.pad[i];
  gated=1;offat=now+dur/2;step=(step+1)%s.length;nextstep+=dur;if((int32_t)(now-nextstep)>=0)nextstep=now+dur;
 }}
static void setpage(int p){if(p!=page){keyoff();controls_off();page=p;}}
static void bankchange(int d){s.bank=(s.bank+d%4+4)%4;dirty=1;}
static void save(void){if(play){say("STOP LOCAL SEQUENCER");return;}if(!plat_store_save(OBJ_SETTINGS,&s,sizeof s)){dirty=0;say("SAVED");}else say("SAVE FAILED");}
static void setchan(int d){int n=clamp(s.channel+d,0,15);if(n!=s.channel){app_panic();s.channel=n;dirty=1;}}
static void qchan(int d){int n=clamp(s.qchan+d,0,15);if(n!=s.qchan){qpanic();for(int i=0;i<27;i++)synthkey[i]=0;s.qchan=n;dirty=1;}}
static void qreset(int d){s.preset=(s.preset+d%6+6)%6;s.q=qfactory(s.preset);qpublish(s.q,s.bpm);dirty=1;}
/* Koala labels rows top-to-bottom, MIDI notes bottom-to-top.
 * Stored destinations remain physical MIDI indices; flip row bits only for labels/order. */
static int koala_order(int midi_index){return midi_index^12;}
static int koala_delta(int midi_index,int delta){return koala_order(clamp(koala_order(midi_index)+delta,0,63));}
static void koala_label(int midi_index,char label[4]){
 int n=koala_order(midi_index);int pad=(n&15)+1;label[0]='A'+(n>>4);
 if(pad>=10){label[1]='0'+pad/10;label[2]='0'+pad%10;label[3]=0;}
 else{label[1]='0'+pad;label[2]=0;}
}
static void knob(int k,int d){if(!d)return;d=clamp(d,-12,12);
 if(page==PADS){if(k==0)s.velocity=clamp(s.velocity+d,1,127);else if(k==1)bankchange(d);else if(k==2)setchan(d);else s.bpm=clamp(s.bpm+d,40,240);}
 if(page==SEQ){if(k==0)s.bpm=clamp(s.bpm+d,40,240);if(k==1){s.length=clamp(s.length+d,1,16);step%=s.length;}if(k==2)s.pad[tr]=koala_delta(s.pad[tr],d);if(k==3)s.vel[tr]=clamp(s.vel[tr]+d,1,127);}
 if(page==MIX||page==FX){int m=page-FX+1; /* MIX=0, FX=1 */ uint8_t*v=&s.macro[m][s.macrobank][k];*v=clamp(*v+d,0,127);cc(20+16*m+s.macrobank*4+k,*v);}
 if(page==KEYS){if(k==0)s.velocity=clamp(s.velocity+d,1,127);else if(k==1)s.octave=clamp(s.octave+d,0,4);else if(k==2)setchan(d);else {mod=clamp(mod+d,0,127);cc(1,mod);}}
 if(page==SETUP){if(k==0)setchan(d);else if(k==1)s.velocity=clamp(s.velocity+d,1,127);else if(k==2){if(play)stop();s.clock=clamp(s.clock+d,0,1);}else s.bpm=clamp(s.bpm+d,40,240);}
 if(page>=QOSC){
  QPatch*p=&s.q;
  if(page==QOSC){if(k==0)p->shape=clamp(p->shape+d,0,127);else if(k==1)p->morph=clamp(p->morph+d,0,127);else if(k==2)p->oct=clamp(p->oct+d,0,4);else p->glide=clamp(p->glide+d,0,127);}
  else if(page==QFILTER){if(k==0)p->cut=clamp(p->cut+d,0,127);else if(k==1)p->res=clamp(p->res+d,0,127);else if(k==2)p->mode=clamp(p->mode+d,0,3);else p->drive=clamp(p->drive+d,0,127);}
  else if(page==QAMP||page==QMOD){uint8_t*v=page==QAMP?p->amp:p->mod;v[k]=clamp(v[k]+d,0,127);}
  else if(page==QMODCTRL){if(k==0)p->modtime=clamp(p->modtime+d,0,127);else if(k==1)p->modtarget=clamp(p->modtarget+d,0,4);else if(k==2)p->moddepth=clamp(p->moddepth+d,0,127);else qchan(d);}
  else if(page==QLFO){if(k==0)p->lshape=clamp(p->lshape+d,0,6);else if(k==1)p->lspeed=clamp(p->lspeed+d,0,127);else if(k==2)p->ltarget=clamp(p->ltarget+d,0,4);else p->ldepth=clamp(p->ldepth+d,0,127);}
  else if(page==QPRESET&&k==0)qreset(d);
 }
 qpublish(s.q,s.bpm);dirty=1;}
void app_input_only(void){uint32_t now=plat_ms(),lk=plat_midi_out_link();uint32_t b=plat_buttons(),k=plat_keys(),down=b&~oldb,kd=k&~oldk;
 if(lk!=linkid){for(int i=0;i<128;i++)refs[i]=0;for(int i=0;i<27;i++){held[i]=0;synthkey[i]=0;}qpanic();for(int i=0;i<8;i++)seqheld[i]=0;ccheld[0]=ccheld[1]=0;play=gated=0;linkid=lk;kd=down=0;}
 uint32_t raw;int port;for(int i=0;i<32&&plat_midi_in(&raw,&port);i++){int st=(raw>>8)&255,n=(raw>>16)&127,v=(raw>>24)&127;if(port!=PORT_USB||(st&15)!=s.qchan)continue;int kind=st&240;if(kind==0x90)qevent(n,v);else if(kind==0x80)qevent(n,0);else if(kind==0xb0){if(n==120||n==123)qpanic();else if(n==74){s.q.cut=v;qpublish(s.q,s.bpm);}else if(n==71){s.q.res=v;qpublish(s.q,s.bpm);}else if(n==1){s.q.morph=v;qpublish(s.q,s.bpm);}}} /* no echo */
 if((b&(1u<<B_OCTDN))&&(b&(1u<<B_OCTUP))&&(down&((1u<<B_OCTDN)|(1u<<B_OCTUP)))){app_panic();say("ALL NOTES OFF");kd=0;}
 else if(down&((1u<<B_OCTDN)|(1u<<B_OCTUP))){int d=down&(1u<<B_OCTUP)?1:-1;if(page==KEYS||page>=QOSC)s.octave=clamp(s.octave+d,0,4);else if(page==MIX||page==FX)s.macrobank=(s.macrobank+d+4)%4;else bankchange(d);dirty=1;}
 if(down&(1u<<B_HOME))setpage(PADS);if(down&(1u<<B_SEQ))setpage(SEQ);if(down&(1u<<B_EDIT))setpage(page>=QOSC?QFILTER:MIX);if(down&(1u<<B_FX))setpage(FX);if(down&(1u<<B_ARP))setpage(page==KEYS?QOSC:KEYS);if(down&(1u<<B_GLO))setpage(SETUP);
 if(down&(1u<<B_ENV))setpage(page==QAMP?QMOD:page==QMOD?QMODCTRL:QAMP);
 if(down&(1u<<B_LFO))setpage(QLFO);
 if(down&(1u<<B_SEL)){if(page==QOSC){s.q.mono^=1;dirty=1;}else if(page==QLFO){s.q.lsync^=1;dirty=1;}else if(page>=QOSC)setpage(QOSC);else setpage(QOSC);qpublish(s.q,s.bpm);}
 if(down&(1u<<B_SAVE))save();
 int d=plat_enc(EN_SELECT);if(d)setpage((page+d%NP+NP)%NP);
 d=plat_enc(EN_PRESET);if(d){if(page>=QOSC)qreset(d);else if(page==SEQ)tr=(tr+d%8+8)%8;else if(page==MIX||page==FX)s.macrobank=(s.macrobank+d%4+4)%4;else bankchange(d);dirty=1;}
 d=plat_enc(EN_ALGO);if(d&&page==SEQ){s.pad[tr]=koala_delta(s.pad[tr],d);dirty=1;}else if(d&&page==SETUP)qchan(d);else if(d&&page==QLFO){s.q.lretrig=clamp(s.q.lretrig+d,0,1);qpublish(s.q,s.bpm);dirty=1;}else if(d&&page==QOSC){s.q.mono=clamp(s.q.mono+d,0,1);qpublish(s.q,s.bpm);dirty=1;}
 for(int j=0;j<4;j++)knob(j,plat_enc(EN_K1+j));
 if(down&(1u<<B_PLAY)){if(page==SEQ){if(play)stop();else start();}else{cc(80,127);ccheld[0]=1;}}
 if(down&(1u<<B_REC)){if(page==SEQ){s.mute[tr]^=1;dirty=1;}else{cc(81,127);ccheld[1]=1;}}
 for(int i=0;i<2;i++)if(ccheld[i]&&!(b&(1u<<(i?B_REC:B_PLAY)))){cc(80+i,0);ccheld[i]=0;}
 for(int i=0;i<27;i++)if(!(k&(1u<<i))){if(held[i]){off(held[i]-1);held[i]=0;}if(synthkey[i]){qevent(synthkey[i]-1,0);synthkey[i]=0;}}
 for(int i=0;i<16;i++)if(kd&(1u<<wk[i])){if(page==SEQ){s.steps[tr]^=1u<<i;dirty=1;}else if(page==PADS||page==MIX||page==FX){int note=36+16*s.bank+i;if(on(note,s.velocity))held[wk[i]]=note+1;}}
 if(page==KEYS){for(int i=0;i<NKEYS;i++)if(kd&(1u<<i)){int n=29+s.octave*12+i;if(on(n,s.velocity))held[i]=n+1;}}

 if(page>=QOSC)for(int i=0;i<27;i++)if(kd&(1u<<i)){int n=29+s.octave*12+i;qevent(n,s.velocity);synthkey[i]=n+1;}
 if(page==SEQ){for(int i=0;i<8;i++)if(kd&(1u<<bk[i]))tr=i;}
 if(page==PADS||page==MIX||page==FX){for(int i=0;i<4;i++)if(kd&(1u<<bk[i])){bankchange(i-s.bank);}}
 oldk=k;oldb=b;tick(now);
}
static void num(int x,int y,int n,uint16_t c){char b[4];int h=n/100,t=(n/10)%10;b[0]='0'+h;b[1]='0'+t;b[2]='0'+n%10;b[3]=0;cv_text(x,y,&FONT_S,b+(h?0:t?1:2),c);}
static void center(int x,int y,const char*t,uint16_t c){cv_text(x-text_w(&FONT_S,t)/2,y,&FONT_S,t,c);}
static void box(int x,int y,const char*l,int v){cv_rect(x,y,56,35,TILE);cv_rect(x,y,56,3,page>=QOSC?RGB(172,134,229):MINT);center(x+28,y+5,l,DIM);num(x+19,y+19,v,SNOW);}
/* The display is a fresh, independently drawn sampler-inspired layout. */
#define PURPLE RGB(172,134,229)
#define PEACH RGB(255,154,118)
#define LIME RGB(190,232,114)
#define BLUE RGB(111,184,235)
static const uint16_t maccol[4]={RGB(250,123,128),RGB(255,178,101),RGB(172,134,229),RGB(113,200,211)};
static void pouch_panel(int x,int y,int w,int h,uint16_t c){cv_rect(x+2,y,w-4,h,c);cv_rect(x,y+2,w,h-4,c);}
static void padbox(int i,int x,int y){int active=held[wk[i]]!=0;uint16_t col=active?LIME:bankcol[s.bank];uint16_t ink=RGB(32,27,40);pouch_panel(x,y,54,31,col);cv_rect(x+3,y+3,48,3,active?SNOW:RGB(48,38,53));char label[4];koala_label(16*s.bank+i,label);cv_text(x+5,y+9,&FONT_S,label,ink);num(x+32,y+13,36+s.bank*16+i,ink);if(active)cv_rect(x+3,y+27,48,2,SNOW);}
static void meters(int mode){for(int i=0;i<4;i++){int x=5+i*59,v=s.macro[mode][s.macrobank][i];pouch_panel(x,48,54,65,TILE);cv_rect(x+12,57,30,49,RGB(53,45,65));int len=v*49/127;if(len)cv_rect(x+12,106-len,30,len,maccol[i]);cv_rect(x+9,104-len,36,3,SNOW);num(x+18,49,v,SNOW);}}
static void footer(void){cv_rect(0,100,240,20,RGB(47,39,54));cv_text(5,104,&FONT_XS,"SONICAIRPOLLUTION - POLKA",DIM);if(dirty)cv_text(197,104,&FONT_XS,"SAVE",GOLD);}
static void draw(void){
 uint16_t ac=page>=QOSC?PURPLE:MINT;
 cv_begin(240,120,BG);
 cv_rect(0,0,240,25,RGB(58,45,64));
 /* tiny original pouch mark */
 pouch_panel(5,4,19,17,MINT);cv_rect(9,8,2,2,BG);cv_rect(17,8,2,2,BG);cv_line(10,15,14,18,BG);cv_line(14,18,19,15,BG);
 cv_text(29,4,&FONT_B,"POCKET POUCH",SNOW);cv_text(198,8,&FONT_XS,"0.3.1",DIM);
 pouch_panel(4,28,158,17,ac);cv_text(9,30,&FONT_S,names[page],BG);cv_text(171,31,&FONT_XS,"USB MIDI",DIM);
 if(page==PADS){for(int j=8;j<16;j++)padbox(j,5+(j%4)*58,49+(3-j/4)*34);}
 else if(page==SEQ){for(int i=0;i<8;i++){int y=48+i*9;static const uint16_t digit[8]={0x2497,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef};for(int yy=0;yy<5;yy++)for(int xx=0;xx<3;xx++)if(digit[i]&(1u<<(14-yy*3-xx)))cv_rect(7+xx,y+yy+1,1,1,i==tr?GOLD:DIM);cv_rect(15,y,6,7,s.mute[i]?DIM:maccol[i%4]);for(int j=0;j<16;j++)pouch_panel(27+j*13,y,11,7,s.steps[i]&(1u<<j)?s.mute[i]?DIM:maccol[i%4]:TILE);if(play)cv_rect(27+((step+s.length-1)%s.length)*13,y,11,2,SNOW);}}
 else if(page==MIX||page==FX)meters(page==MIX?0:1);
 else if(page==KEYS){for(int i=0;i<16;i++){int x=4+i*14;pouch_panel(x,55,12,49,held[wk[i]]?MINT:SNOW);}center(120,108,"CHROMATIC MIDI",DIM);}
 else if(page==SETUP){center(120,57,"MIDI CLOCK SEND",DIM);pouch_panel(71,81,98,24,s.clock?LIME:TILE);center(120,86,s.clock?"ON":"OFF",s.clock?BG:SNOW);}
 else if(page>=QOSC){QPatch*p=&s.q;
  if(page==QOSC){center(120,49,p->mono?"MONO / GLIDE":"8 VOICE POLY",PEACH);cv_rect(6,70,228,45,TILE);cv_line(7,92,233,92,DIM);int cy=92,old=cy;for(int x=0;x<216;x++){float t=(x%72)/72.f;float sa=t*2-1,pu=t<(.11f+.78f*QU(p->morph))?1.f:-1.f,sub=(x%144)/72.f-1.f,blend=QU(p->shape)*3.f;float f=blend<1?sa+(pu-sa)*blend:blend<2?pu+(sub-pu)*(blend-1):sub+(qsine(t)*.5f-sub)*(blend-2);int y=cy+(int)(f*18);if(x){cv_line(x+11,old,x+12,y,PURPLE);cv_line(x+11,old+1,x+12,y+1,PURPLE);}old=y;}}
  else if(page==QFILTER){center(120,49,qfilters[p->mode],PEACH);cv_rect(6,68,228,48,TILE);int old=90,cut=20+p->cut*1.35f;for(int x=0;x<218;x++){float d=(x-cut)*.065f;float lp=1.f/(1.f+d*d);float shelf=(1.f-fm_clampf(d,-1.f,1.f))*.5f;float bump=lp*QU(p->res)*.48f;float f=p->mode==0?shelf+bump:p->mode==1?1.f-shelf+bump:p->mode==2?lp+bump:1.f-lp;int y=111-(int)(fm_clampf(f,0.f,1.3f)*29);if(x)cv_line(x+9,old,x+10,y,PURPLE);old=y;}}
  else if(page==QAMP||page==QMOD){uint8_t*v=page==QAMP?p->amp:p->mod;cv_rect(6,48,228,68,TILE);int x=8,y=109,x1=x+10+v[0]/3,x2=x1+10+v[1]/3,x3=x2+40,x4=x3+10+v[3]/3,ys=y-v[2]*42/127;for(int i=0;i<2;i++){cv_line(x,y+i,x1,59+i,PURPLE);cv_line(x1,59+i,x2,ys+i,PURPLE);cv_line(x2,ys+i,x3,ys+i,PEACH);cv_line(x3,ys+i,x4,y+i,PURPLE);}pouch_panel(x1-2,57,5,5,GOLD);pouch_panel(x2-2,ys-2,5,5,GOLD);pouch_panel(x3-2,ys-2,5,5,GOLD);}
  else if(page==QMODCTRL){center(120,57,qtargets[p->modtarget],PEACH);pouch_panel(8,83,224,23,TILE);int pos=9+222*p->moddepth/127;cv_rect(pos-2,85,4,19,PURPLE);cv_rect(119,85,2,19,DIM);}
  else if(page==QLFO){center(120,49,qlfos[p->lshape],PEACH);cv_rect(6,68,228,48,TILE);int old=92;for(int x=0;x<215;x++){float t=(x%72)/72.f,f=p->lshape==0?qsine(t):p->lshape==1?t<.5f?1.f:-1.f:p->lshape==2?1.f-4.f*fm_fabsf(t-.5f):p->lshape==3?1.f-2*t:p->lshape==4?2*t-1.f:p->lshape==5?(x/24)%2?.6f:-.7f:((x*739u+151u)%31)/15.f-1;int y=92+(int)(f*16.f);if(x)cv_line(x+10,old,x+11,y,PURPLE);old=y;}}
  else if(page==QPRESET){center(120,52,"ORIGINAL PATCHES",DIM);pouch_panel(8,77,224,33,PURPLE);center(120,86,qnames[s.preset],BG);}
 }
 cv_blit(0,0);cv_begin(240,120,BG);
 if(page==PADS){for(int j=0;j<8;j++)padbox(j,5+(j%4)*58,(1-j/4)*34);char bank[2]={'A'+s.bank,0};pouch_panel(5,70,56,24,bankcol[s.bank]);cv_text(10,74,&FONT_S,"BANK",BG);cv_text(47,74,&FONT_S,bank,BG);cv_text(68,73,&FONT_XS,"VEL",DIM);num(91,70,s.velocity,SNOW);cv_text(126,73,&FONT_XS,"CH",DIM);num(148,70,s.channel+1,SNOW);cv_text(179,73,&FONT_XS,"BPM",DIM);num(204,70,s.bpm,SNOW);footer();cv_blit(0,120);return;}
 if(page==SEQ){cv_text(6,3,&FONT_XS,"TRACK",DIM);num(48,1,tr+1,GOLD);cv_text(78,3,&FONT_XS,"PAD",DIM);char pdlabel[4];koala_label(s.pad[tr],pdlabel);cv_text(110,2,&FONT_S,pdlabel,SNOW);pouch_panel(171,0,60,17,s.mute[tr]?RED:play?LIME:TILE);center(201,2,s.mute[tr]?"MUTE":play?"RUN":"STOP",s.mute[tr]||play?BG:SNOW);box(3,28,"BPM",s.bpm);box(62,28,"STEPS",s.length);cv_rect(121,28,56,35,TILE);cv_rect(121,28,56,3,MINT);center(149,33,"PAD",DIM);center(149,47,pdlabel,SNOW);box(180,28,"VEL",s.vel[tr]);}
 if(page==MIX||page==FX){int m=page==MIX?0:1;for(int i=0;i<4;i++)box(3+i*59,28,"CC",20+16*m+4*s.macrobank+i);cv_text(6,4,&FONT_XS,"MACRO BANK",DIM);num(94,2,s.macrobank+1,PEACH);cv_text(132,4,&FONT_XS,"MIDI LEARN",GOLD);}
 if(page==KEYS){box(3,28,"VEL",s.velocity);box(62,28,"OCT",s.octave);box(121,28,"CH",s.channel+1);box(180,28,"MOD",mod);}
 if(page==SETUP){cv_text(6,4,&FONT_XS,"ALGO: SYNTH CH",DIM);num(127,2,s.qchan+1,GOLD);box(3,28,"CH",s.channel+1);box(62,28,"VEL",s.velocity);box(121,28,"CLOCK",s.clock);box(180,28,"BPM",s.bpm);}
 if(page>=QOSC){QPatch*p=&s.q;const char*const l[7][4]={{"SHAPE","MORPH","OCT","GLIDE"},{"CUT","RES","MODE","DRIVE"},{"ATTACK","DECAY","SUSTAIN","RELEASE"},{"ATTACK","DECAY","SUSTAIN","RELEASE"},{"TIME","TARGET","DEPTH","SYN CH"},{"SHAPE","SPEED","TARGET","DEPTH"},{"PRESET","--","--","--"}};
 int val[7][4]={{p->shape,p->morph,p->oct,p->glide},{p->cut,p->res,p->mode+1,p->drive},{p->amp[0],p->amp[1],p->amp[2],p->amp[3]},{p->mod[0],p->mod[1],p->mod[2],p->mod[3]},{p->modtime,p->modtarget+1,p->moddepth,s.qchan+1},{p->lshape+1,p->lspeed,p->ltarget+1,p->ldepth},{s.preset+1,0,0,0}};
 for(int j=0;j<4;j++)box(3+j*59,28,l[page-QOSC][j],val[page-QOSC][j]);cv_text(6,4,&FONT_XS,"SYNTH VOICES",DIM);num(108,2,qactive,PEACH);cv_text(160,4,&FONT_XS,"CH",DIM);num(188,2,s.qchan+1,GOLD);
 }
 center(120,76,(int32_t)(msgend-plat_ms())>0?msgbuf:page==SEQ?"WHITE STEPS / BLACK TRACKS":page==SETUP?"OCT +/- TOGETHER: PANIC":page==QOSC?"SEL: MONO/POLY":page==QLFO?(s.q.lsync?"SYNC ON / ALGO RETRIG":"FREE / SEL SYNC"):page>=QOSC?"PRESET: ORIGINAL SOUNDS":"PLAY/REC: LEARN CC 80/81",GOLD);
 footer();cv_blit(0,120);}
void app_ui_init(void){draw();}
void app_frame(void){app_input_only();uint32_t now=plat_ms();if(now-paint>=48){draw();paint=now;}uint32_t lights=0;for(int i=0;i<27;i++)if(held[i]||synthkey[i])lights|=1u<<i;if(page==SEQ)for(int i=0;i<16;i++)if(s.steps[tr]&(1u<<i))lights|=1u<<wk[i];plat_lights((1u<<B_HOME)|(play?LED_PLAY_GREEN:0)|(dirty?1u<<B_SAVE:0),lights,0,0,0);}




