#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <string>
#include <cstddef>
#include "patches.h"
#include "atlas.h"
#include "takes.h"

#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <atomic>
using namespace std;
using I=intptr_t;
struct FX;
using Dispatch=I(*)(FX*,int,int,I,void*,float);
using Process=void(*)(FX*,float**,float**,int);
struct FX{
 int magic=0x56737450; Dispatch dispatch; Process old;
 void(*set)(FX*,int,float); float(*get)(FX*,int);
 int programs=1,params=37,inputs=0,outputs=2,flags=1|16|256;
 I res1=0,res2=0;int delay=0,q1=0,q2=0;float ratio=1;
 void *object=nullptr,*user=nullptr;int id=0x52665734,version=4200;
 Process run;void *dbl=nullptr;char future[56]={};
};
static_assert(sizeof(FX)==192);
struct Event{int type,size,delta,flags,len,off;unsigned char msg[4];int extra;};
struct Queue{int n; I reserved; Event *ev[2];};
struct Hit{int delta,s,a,b;};

const char* labels[]={"Breath","Shine","Glide","Bite","VibRate","Depth","Bend","Space","Air","Level","Edge","Echo","Attack","Release","Width","Drift","Time","Scoop","Source","H1","H2","H3","H4","H5","H6","H7","H8","H9","H10","H11","H12","Body","Bloom","Tongue","Motion","Double","VibIn"};
const int W=860,H=646;
struct Rect16{short top,left,bottom,right;};
float editorZoom(){
 auto dpi=reinterpret_cast<UINT(WINAPI*)()>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForSystem"));
 float scale=dpi?dpi()/96.f:1.f;
 float fit=min((GetSystemMetrics(SM_CXSCREEN)-60.f)/W,(GetSystemMetrics(SM_CYSCREEN)-180.f)/H);
 return max(1.f,min(min(2.5f,scale),floorf(fit*4)*.25f));
}
static const char* effect="Reef Winds 4";
float sat(float x){return min(1.f,max(0.f,x));}
const double tau=6.283185307179586;
struct Reef:FX{
 float zoom=editorZoom();
 Rect16 area={0,0,short(roundf(zoom*H)),short(roundf(zoom*W))};
 atomic<float> p[37];
 Dispatch host=nullptr;HWND wnd=nullptr;ULONG_PTR gdip=0;
 int drag=-1,y0=0;float v0=0;wstring filename;
 atomic<int> mon[5]{};int timer=0; unsigned visual=0;
 #include "express.h"
 float pitchDrift=0;
 void closeUI();bool openUI(HWND);void paint(HDC);
 void apply(int);void notify(int,float);void file(bool);
 int source(){return clamp(int(p[18]*10+.5f),0,10);}
 float sr=48000;
 int note=-1,idx=0,ne=0,rest=999999,age=0;Hit events[4096];
 float breath=0,bite=0,bend=0,amp=0,pressure=0,jaw=0,pb=0,vel=0;
 float pitch=69,lop=0,echol=0,echor=0;
 int glide=0;float step=0;
 bool cc=false,at=false; double phase=0,lfo=0;
 float bufL[262144]={},bufR[262144]={}; unsigned rng=92;
 HANDLE mapping=nullptr;volatile unsigned *meter=nullptr;
 Reef(){
  for(int i=0;i<37;i++)p[i]=factory[0][i];
  // Session-local meters, no disk writes on the audio thread.
  mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,128,"Local\\ReefWinds410");
  if(mapping)meter=(unsigned*)MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,128);
 }
 ~Reef(){closeUI();if(meter)UnmapViewOfFile((void*)meter);if(mapping)CloseHandle(mapping);}
 #include "gate.h"
 void audio(float** out,int n,bool add){
  int it=0;float peak=0,par[37];for(int i=0;i<37;i++)par[i]=p[i];
  float rate=3+4*par[4],range=max(1.f,roundf(12*par[6])),curve=1.65f-1.3f*par[0];
  float aP=1-expf(-1/(.00215f*sr)),aJ=1-expf(-1/(.012f*sr)),aB=1-expf(-1/(.0027f*sr)),aR=1-expf(-1/((.003f+.11f*par[13]*par[13])*sr));
  float aAttack=1-expf(-1/((.0009f+.043f*par[12]*par[12])*sr));
  const float aCut=1-expf(-1.f/(.00115f*sr)),aQuick=1-expf(-1.f/(.00145f*sr));
  const float echoTime=.05f+.50f*par[16];
  const int id=clamp(int(par[18]*10+.5f),0,10);
  const float aW=1-expf(-1/(sr*(id==4?.105f:id==1?.065f:.049f)));
  const float aG=1-expf(-1/(sr*(id==1?.039f:.080f)));
  int control=0;
  float slow=1-expf(-1/(.00010f*sr));
  const int mask=262143;
  for(int j=0;j<n;j++){
   while(it<ne&&events[it].delta<=j)event(events[it++]);
   ++clockSamples;
   if(gateChanged){control=0;gateChanged=false;}
   if(note<0&&rest<999999)rest++;
   if(glide>0){pitch+=step;if(!--glide&&note>=0)pitch=note;}
   float power=cc||at?breath:vel*.72f;
   pressure+=aP*(power-pressure);jaw+=aJ*(bite-jaw);pb+=aB*(bend-pb);
   wind+=aW*(pressure-wind);grow+=aG*(wind-grow);
   const bool cut=(cc||at)&&(dryGate||breath<=.008f);
   float target=note<0||cut?0.f:powf(max(0.f,pressure),curve);
   if(retrigSamples>0){target=0;--retrigSamples;amp*=expf(-1.f/(.00044f*sr));}
   float speed=target>amp?(backToBack&&par[12]<=.15f?max(aAttack,aQuick):aAttack):
               (cut && par[13]<=.17f?aCut:aR);
   amp+=speed*(target-amp);
   if(amp<1e-8f)amp=0;
   drySide=0; float dry=0,stereo=0;
   if(amp>0){
    if(age<sr*3)age++;
    float attack=transition*expf(-takeAge/timing[id][2]);
    takeAge+=1.f/sr;gesture=min(3.f,gesture+1.f/sr);
    float surge=sat((gesture-timing[id][0])/(id==7?.075f:.215f));
    float wobble=par[36]*surge*surge*(3-2*surge)*(1-jaw)*sat(pressure*2);
    float driftLfo=1.f+par[34]*.032f*sinf(tau*pitchDrift);
    lfo+=rate*driftLfo/sr;lfo-=floor(lfo);
    float vib=par[3]<.5f?float((.59f*jaw*par[5]+wobble*(id==7?.53f:.36f))*sin(tau*lfo)):-jaw*par[5];

    pitchDrift+=.52f/sr;if(pitchDrift>=1)pitchDrift-=1;
    float movement=par[15]*(.044f*sinf(tau*pitchDrift)+.031f*sinf(tau*pitchDrift*3));
    float hz=440*exp2f((pitch-69+vib+range*pb+movement-(transition>.5f?.58f*par[17]*attack:0.f))/12);
    phase+=hz/sr;phase-=floor(phase);
    float unison=timing[id][1]*(1+.29f*sinf(tau*pitchDrift)+.21f*attack)*.00057762f;
    ensemble+=hz*(1+unison)/sr;ensemble-=floor(ensemble);
    chorus+=hz*(1-.84f*unison)/sr;chorus-=floor(chorus);
    if(control--<=0){spectrum(par,hz,attack,id);control=23;}
    float y=wave4(id,par,hz,attack);
    rng=rng*1664525u+1013904223u;float noise=int32_t(rng)*(1.f/2147483648.f);
    lop+=slow*(noise-lop);
    noisefast+=min(.97f,32000.f/sr)*(noise-noisefast);
    noiseslow+=min(.85f,11500.f/sr)*(noise-noiseslow);
    float air=par[8]*(.032f+.18f*attack+.025f*(1.f-pressure))*(noisefast-noiseslow+.25f*(noise-lop));
    float airSpike=(id==8?.14f:id==0||id==9?.094f:.053f)*par[33]*(attack+sat(pressure-wind)*.55f);
    dry=amp*(y+air+airSpike*(noisefast-noiseslow));
   }
   auto tap=[&](float* buf,float t){int delay=int(sr*t);return validDelay>=delay?buf[(idx-delay)&mask]:0.f;};
   float wideL=.43f*tap(bufL,.0227f)+.33f*tap(bufR,.053f)-.22f*tap(bufL,.0791f)+.26f*tap(bufR,.112f);
   float wideR=.41f*tap(bufR,.0301f)-.32f*tap(bufL,.064f)+.28f*tap(bufR,.0913f)+.25f*tap(bufL,.131f);
   echol+=.29f*(tap(bufR,echoTime)-echol);
   echor+=.29f*(tap(bufL,echoTime*1.5f)-echor);
   float l=wideL*par[7]*.54f+echol*par[11]*.46f;
   float r=wideR*par[7]*.54f+echor*par[11]*.46f;
   bufL[idx]=dry+l*.61f;bufR[idx]=dry+r*.61f;idx=(idx+1)&mask;if(validDelay<mask)++validDelay;
   auto frac=[&](float* buf,float t){
    float offset=t*sr;int u=int(offset);
    if(validDelay<=u)return 0.f;return blend(buf[(idx-u)&mask],buf[(idx-u-1)&mask],offset-u);
   };
   float spread=.00072f*sinf(tau*pitchDrift);
   stereo=drySide+par[14]*.15f*(frac(bufL,.0123f+spread)-frac(bufR,.0187f-spread));
   auto limit=[](float v){return abs(v)<.76f?v:copysignf(.76f+.16f*tanhf((abs(v)-.76f)/.16f),v);};
   float L=limit((dry+l+stereo)*par[9]),R=limit((dry+r-stereo)*par[9]);
   if(add){out[0][j]+=L;out[1][j]+=R;}else{out[0][j]=L;out[1][j]=R;}
   peak=max(peak,abs(L));
  }
  mon[0]=int(breath*127+.5f);mon[1]=int(bite*111+.5f);mon[2]=int(bend*100);mon[3]=max(int(peak*100),int(mon[3]*.94f));mon[4]=note+1;
  int next=0;
  for(;it<ne;++it){Hit h=events[it];h.delta-=n;events[next++]=h;}
  ne=next;if(meter){meter[0]++;meter[11]=unsigned(peak*1000000);meter[13]=unsigned(sr);meter[14]=max(unsigned(meter[14]),unsigned(peak*1000000));meter[15]=note+1;meter[16]=unsigned((pb+1)*10000);meter[17]=unsigned(pressure*1000);}
 }
};
#include "editor.h"
I dispatch(FX*fx,int op,int i,I v,void* ptr,float f){
 auto a=static_cast<Reef*>(fx);
 auto str=[&](const char* s){if(ptr)strcpy((char*)ptr,s);return 1;};
 if(op>=6&&op<=8&&(i<0||i>=37))return 0;
 switch(op){
 case 0:return 1;
 case 1:delete a;return 1;
 case 5:return str("Reef Winds 4");

 case 6:return str(unit(i));
 case 7:{char text[9]={};formatVal(text,i,a->p[i]);return str(text);}
 case 13:if(ptr){*(Rect16**)ptr=&a->area;return 1;}return 0;
 case 14:return a->openUI((HWND)ptr);
 case 15:a->closeUI();return 1;
 case 19:return 1;
 case 8:return str(labels[i]);
 case 10:if(f>=8000&&f<=384000)a->sr=f;return 1;
 case 11:return 1;
 case 12:if(!v){a->silence(true);a->ne=0;}return 1;
 case 25:{auto q=(Queue*)ptr;if(!q)return 0;
  auto ev=reinterpret_cast<Event**>((char*)ptr+offsetof(Queue,ev));
  for(int k=0;k<q->n&&a->ne<4096;k++){
   auto e=ev[k];if(!e||e->type!=1)continue;
   const int pos=max(0,e->delta);
   int at=a->ne++;
   while(at>0&&a->events[at-1].delta>pos){a->events[at]=a->events[at-1];--at;}
   a->events[at]={pos,e->msg[0],e->msg[1]&127,e->msg[2]&127};
  }return 1;}
 case 26:return i>=0&&i<37&&i!=18;
 case 35:return 2;
 case 45:case 48:return str(effect);
 case 47:return str("EWI Workshop");
 case 49:return 4200;
 case 51:return ptr&&(!strcmp((char*)ptr,"receiveVstEvents")||!strcmp((char*)ptr,"receiveVstMidiEvent"));
 case 52:return I(a->sr*4);
 case 58:return 2400;
 case 78:return 1;
 }
 return 0;
}
extern "C" __declspec(dllexport) FX* VSTPluginMain(Dispatch host){
 auto a=new Reef(); a->host=host;
 a->dispatch=dispatch;
 a->run=[](FX*x,float**,float**o,int n){static_cast<Reef*>(x)->audio(o,n,false);};
 a->old=[](FX*x,float**,float**o,int n){static_cast<Reef*>(x)->audio(o,n,true);};
 a->set=[](FX*x,int k,float v){if(k>=0&&k<37&&isfinite(v))static_cast<Reef*>(x)->p[k]=sat(v);};
 a->get=[](FX*x,int k)->float{return k>=0&&k<37?float(static_cast<Reef*>(x)->p[k]):0;};
 return a;
}


