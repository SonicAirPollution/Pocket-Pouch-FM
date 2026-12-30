/* SPDX-License-Identifier: MPL-2.0
 * Original wave-blend synthesizer, not Koala/Quokka code or presets. */
#pragma once
#include "fastmath.h"
#define QFS 44100.f
#define QN 8
#define QU(x) ((float)(x)*(1.f/127.f))
typedef struct{uint8_t shape,morph,oct,mono,glide,mode,cut,res,drive,amp[4],mod[4],modtarget,moddepth,modtime,lshape,lspeed,ltarget,ldepth,lsync,lretrig;} QPatch;
static const char*const qnames[]={"POUCH BASS","VELVET PAD","DUST HIT","PULSE LEAD","HOLLOW AIR","INIT"};
static const char*const qtargets[]={"PITCH","SHAPE","MORPH","CUTOFF","AMP"};
static const char*const qfilters[]={"LOWPASS","HIGHPASS","BANDPASS","NOTCH"};
static const char*const qlfos[]={"SINE","SQUARE","TRI","SAW","RAMP","HOLD","NOISE"};
static QPatch qfactory(int p){
 QPatch a={18,64,2,0,0,0,100,20,12,{4,43,100,50},{3,50,0,45},3,64,64,0,40,3,64,0,1};
 if(p==0){a.shape=34;a.cut=63;a.res=69;a.drive=60;a.mono=1;a.glide=30;a.amp[2]=80;a.moddepth=100;}
 if(p==1){a.shape=10;a.cut=74;a.res=22;a.amp[0]=91;a.amp[3]=109;a.moddepth=86;a.lspeed=25;a.ldepth=80;}
 if(p==2){a.shape=124;a.cut=87;a.mode=2;a.amp[0]=0;a.amp[1]=27;a.amp[2]=0;a.amp[3]=22;a.moddepth=109;}
 if(p==3){a.shape=50;a.morph=42;a.cut=103;a.res=45;a.mono=1;a.glide=17;a.ltarget=0;a.ldepth=67;}
 if(p==4){a.shape=86;a.morph=78;a.mode=1;a.cut=48;a.amp[0]=74;a.amp[3]=96;a.lshape=5;a.lspeed=24;a.ldepth=80;}
 return a;
}
static int qvalid(const QPatch*p){const uint8_t*b=(const uint8_t*)p;for(unsigned i=0;i<sizeof(*p);i++)if(b[i]>127)return 0;return p->oct<=4&&p->mono<=1&&p->mode<=3&&p->modtarget<=4&&p->ltarget<=4&&p->lshape<=6&&p->lsync<=1&&p->lretrig<=1;}
typedef struct {float ph,sub,lp,hold,ae,me,hz,target,vel,ic1,ic2,g,inc,sh,mo,am;uint8_t note,ast,mst,on;uint32_t age;} QVoice;
static QVoice qv[QN];static uint8_t qheld[128];static uint32_t qorder[128],qage,qrng,qsamp;static float qphase,qgain,qsin[257],qhz[128],qbpm=120.f;static volatile uint8_t qwr,qrd,qkill,qbi;static volatile uint8_t qactive;static uint16_t qevents[64];static QPatch qbuf[2],qp;
static float qnoise(void){qrng^=qrng<<13;qrng^=qrng>>17;qrng^=qrng<<5;return ((float)(qrng>>8)*(1.f/8388608.f))-1.f;}
static inline float qwrap(float x){return x>=1.f?x-1.f:x;}
static float qsine(float p){float z=p*256.f;int i=(int)z;float t=z-i;return qsin[i&255]+t*(qsin[(i+1)&255]-qsin[i&255]);}
static void qclear(void){for(int i=0;i<QN;i++)qv[i]=(QVoice){0};for(int i=0;i<128;i++){qheld[i]=0;qorder[i]=0;}qactive=0;}
static void qinit(QPatch p){for(int i=0;i<257;i++)qsin[i]=fm_sinf(FM_TWO_PI*i/256.f);for(int i=0;i<128;i++)qhz[i]=440.f*fm_exp2f((i-69)/12.f);qclear();qwr=qrd=qkill=qbi=0;qage=qsamp=0;qrng=0x9a139ac5u;qphase=qgain=0;qbuf[0]=qbuf[1]=qp=p;}
static void qpublish(QPatch p,float bpm){uint8_t i=qbi^1u;qbuf[i]=p;qbpm=bpm;__asm__ volatile("":::"memory");qbi=i;}
static void qevent(int n,int v){if(n<0||n>127)return;uint8_t w=qwr,nn=(w+1)&63;if(nn==qrd){qkill=1;return;}qevents[w]=(uint16_t)(n|(v<<8));__asm__ volatile("":::"memory");qwr=nn;}
static void qpanic(void){qkill=1;}
static float qfreq(int n){return qhz[clamp(n+12*((int)qp.oct-2),0,127)];}
static void qstart(QVoice*v,int n,int velocity,int legato){
 float last=v->hz;
 if(!legato){*v=(QVoice){0};v->ast=v->mst=1;v->lp=qp.lretrig?0:qphase;v->hold=qnoise();}
 v->note=n;v->on=1;v->target=qfreq(n);v->hz=legato&&qp.glide&&last>0?last:v->target;v->vel=QU(velocity);v->age=++qage;
}
static void qrelease(QVoice*v){if(v->on){v->ast=4;v->mst=4;}}
static void qhandle(int n,int velocity){
 if(velocity){qheld[n]=velocity;qorder[n]=++qage;
  if(qp.mono){qstart(&qv[0],n,velocity,qv[0].on&&qv[0].ast!=4);return;}
  int slot=-1;uint32_t oldest=0xffffffffu;
  for(int i=0;i<QN;i++)if(qv[i].on&&qv[i].note==n){slot=i;break;}
  if(slot<0)for(int i=0;i<QN;i++)if(!qv[i].on){slot=i;break;}
  if(slot<0)for(int i=0;i<QN;i++)if(qv[i].age<oldest){oldest=qv[i].age;slot=i;}
  qstart(&qv[slot],n,velocity,0);
 }else{qheld[n]=0;if(qp.mono){if(qv[0].note!=n)return;int last=-1;uint32_t age=0;for(int i=0;i<128;i++)if(qheld[i]&&qorder[i]>=age){age=qorder[i];last=i;}
 if(last>=0)qstart(&qv[0],last,qheld[last],1);else qrelease(&qv[0]);}
 else for(int i=0;i<QN;i++)if(qv[i].on&&qv[i].note==n)qrelease(&qv[i]);}}
static float qtime(int n){float x=QU(n);return .0015f+6.f*x*x*x;}
static void qenv(float*e,uint8_t*st,const float rate[3],float sustain){
 if(*st==1){*e+=rate[0];if(*e>=1.f){*e=1;*st=2;}}
 else if(*st==2){*e-=rate[1];if(*e<=sustain){*e=sustain;*st=3;}}
 else if(*st==3)*e=sustain;
 else if(*st==4){*e-=rate[2];if(*e<=0){*e=0;*st=0;}}}
static float qblep(float p,float dt){if(p<dt){float z=p/dt;return z+z-z*z-1.f;}if(p>1.f-dt){float z=(p-1.f)/dt;return z*z+z+z+1.f;}return 0;}
static float qosc(QVoice*v,float dt){
 float p=v->ph,d=v->mo*.78f+.11f,pd=p-d;if(pd<0)pd+=1;
 float a=2*p-1-qblep(p,dt);float b=(p<d?1.f:-1.f)+qblep(p,dt)-qblep(pd,dt);
 float c=2*v->sub-1-qblep(v->sub,dt*.5f);float w=v->sh*3.f;float out=w<1?a+(b-a)*w:w<2?b+(c-b)*(w-1):c+(qnoise()-c)*(w-2);
 v->ph=qwrap(p+dt);v->sub=qwrap(v->sub+dt*.5f);
 float x=out*(1.f+v->mo*.6f);return x/(1.f+fm_fabsf(x)*.25f);}
static float qlfo(QVoice*v,float inc){
 float p=v->lp;v->lp=qwrap(p+inc);if(v->lp<p)v->hold=qnoise();
 switch(qp.lshape){case 0:return qsine(p);case 1:return p<.5f?1.f:-1.f;case 2:return 1.f-4.f*fm_fabsf(p-.5f);case 3:return 1.f-2*p;case 4:return 2*p-1;case 5:return v->hold;default:return qnoise();}}
static void qrender(int32_t*lr,uint32_t n,uint32_t gain){
 QPatch next=qbuf[qbi];if(next.mono!=qp.mono)qclear();qp=next;
 if(qkill){qclear();qrd=qwr;qkill=0;}
 while(qrd!=qwr){uint16_t e=qevents[qrd];qrd=(qrd+1)&63;qhandle(e&127,e>>8);}
 float ar[3]={1.f/(QFS*qtime(qp.amp[0])),(1.f-QU(qp.amp[2]))/(QFS*qtime(qp.amp[1])),1.f/(QFS*qtime(qp.amp[3]))};
 float stretch=.125f+QU(qp.modtime)*3.875f;
 float mr[3]={1.f/(QFS*qtime(qp.mod[0])*stretch),(1.f-QU(qp.mod[2]))/(QFS*qtime(qp.mod[1])*stretch),1.f/(QFS*qtime(qp.mod[3])*stretch)};
 static const float sync[]={.125f,.25f,.5f,1.f,2.f,4.f,8.f,16.f};
 float li=qp.lsync?qbpm/60.f*sync[qp.lspeed>>4]/QFS:(.03f+QU(qp.lspeed)*QU(qp.lspeed)*20.f)/QFS;
 float cutoff=30.f*fm_exp2f(QU(qp.cut)*9.f),k=2.f-QU(qp.res)*1.87f,drive=1.f+QU(qp.drive)*8.f,glide=1.f/(1.f+QFS*qtime(qp.glide));
 float ampS=QU(qp.amp[2]),modS=QU(qp.mod[2]),amod=((int)qp.moddepth-64)/63.f,lmod=((int)qp.ldepth-64)/63.f;
 unsigned active=0;
 for(unsigned i=0;i<n;i++){float sum=0;active=0;qphase=qwrap(qphase+li);
  for(int j=0;j<QN;j++){QVoice*v=&qv[j];if(!v->on)continue;
   qenv(&v->ae,&v->ast,ar,ampS);qenv(&v->me,&v->mst,mr,modS);if(!v->ast){v->on=0;continue;}active++;
   float lf=qlfo(v,li);v->target=qfreq(v->note);v->hz+=qp.glide&&qp.mono?glide*(v->target-v->hz):v->target-v->hz;
   if((qsamp&15u)==0||v->inc==0){float m[5]={0,0,0,0,0};m[qp.modtarget]+=v->me*amod;m[qp.ltarget]+=lf*lmod;
    v->inc=fm_clampf(v->hz*fm_exp2f(m[0]*2.f)/QFS,.00002f,.43f);v->sh=fm_clampf(QU(qp.shape)+m[1],0.f,1.f);v->mo=fm_clampf(QU(qp.morph)+m[2],0.f,1.f);v->am=fm_clampf(1.f+m[4],0.f,1.5f);
    float cf=fm_clampf(cutoff*fm_exp2f(m[3]*5.f),20.f,16000.f);v->g=fm_tanf(FM_PI*cf/QFS);}
   float x=qosc(v,v->inc)*drive;x=x/(1.f+fm_fabsf(x));float g=v->g;
   float a1=1.f/(1.f+g*(g+k)),a2=g*a1,a3=g*a2,z=x-v->ic2;
   float b=a1*v->ic1+a2*z,l=v->ic2+a2*v->ic1+a3*z;v->ic1=2*b-v->ic1;v->ic2=2*l-v->ic2;
   float h=x-k*b-l,y=qp.mode==0?l:qp.mode==1?h:qp.mode==2?b:h+l;
   sum+=y*v->ae*v->vel*v->am;
  }
  qsamp++;float x=sum*(qp.mono?.68f:.21f);x=x/(1.f+fm_fabsf(x));qgain+=.004f*((float)gain/4096.f-qgain);
  int32_t sample=(int32_t)(fm_clampf(x*qgain,-.95f,.95f)*8300000.f);*lr++=sample;*lr++=sample;
 }qactive=active;
}

