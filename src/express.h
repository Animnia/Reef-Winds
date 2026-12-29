// Per-note instruments. Input pressure drives quick and slow air paths independently.
struct Pair4 {float c=0,s=0,lc=0,ls=0;};
Pair4 tone[32]{},goal[32]{};
float noisefast=0,noiseslow=0,wind=0,puff=0,extra=0,airGate=0;
float grow=0,drySide=0,takeAge=0,gesture=0,tongue=0,transition=0,diverge=0;
double ensemble=0,chorus=0;
int zone=1;
static float blend(float a,float b,float r){return a+(b-a)*r;}
static float bell(float a){return expf(-a*a);}
void articulate(bool tied,int key){
 int v=source();
 zone=v>=10?1:(key<regions[v][0]?0:key<regions[v][1]?1:2);
 takeAge=0;transition=tied?.26f:1.f;gesture=0;
 if(!tied){ensemble=phase;chorus=phase;grow=0;}
}
void spectrum(const float* par,float hz,float attack,int id){
 const int stride=id==8?1:2;
 const float key=clamp((pitch-58)/stride,0.f,32.f/stride);
 const int base=min(32/stride-1,int(key)),slot=base*stride;
 const float u=key-base;
 const float drive=par[32],motion=par[34],pan=par[14];
 const float airChange=clamp((pressure-wind)*3.3f,-1.f,1.f);
 const float expn=clamp((pressure-.61f)*1.64f+.53f*airChange,-1.f,1.f);
 float pos=0;
 if(id<10){
  float q=takeAge*1000/takeLength[id][zone];
  if(q>1.f){float r=fmodf((q-1.f)*1.32f,2.f);q=1.f-.73f*min(r,2-r);}
  pos=79.f*sat(q);
 }
 const int frame=min(78,int(pos));
 float power=0;
 const float blow=clamp(pressure+.26f*airChange,0.f,1.f);
 for(int h=0;h<32;h++){
  const int k=h+1;float f=hz*k;
  if(f>=min(sr*.465f,17700.f)||(h<12&&par[19+h]<.0001f)||(id==10&&h>=12)){goal[h]={};continue;}
  float px=0,py=1,db=0,dx=0,dy=0;
  if(id==10){db=66*par[19+h]-60;}
  else{
   auto &a=atlas[id][slot],&b=atlas[id][slot+stride];
   auto at=[&](int i){return blend(a[i][h],b[i][h],u);};
   auto mov=[&](int i){return h>=16?0.f:blend(takes[id][zone][frame][i][h],takes[id][zone][frame+1][i][h],pos-frame);};
   db=blend(at(1),at(expn<0?0:2),abs(expn)) +at(3)*attack*par[33]*1.28f;
   if(h<12)db+=66*(par[19+h]-factory[id][19+h]);
   else db+=max(-36.f,66*(par[30]-factory[id][30]));
   float bright=log2f(float(k));
   float dyn=0,form=0;
   // These are different transfer functions, including distinct frequency and pressure dependencies.
   switch(id){
   case 0:case 9: // short reed bite followed by a slower, rounder body
    dyn=(wind-.57f)*1.18f*bright+airChange*bell((f-2350)/1350)*4.5f;
    if(k>=4)dyn+=par[33]*8.f*expf(-takeAge/.104f)*transition-(wind-.58f)*13.f-1.1f;
    form=1.2f*bell((f-1550)/800)+par[33]*attack*3.8f*bell((f-3300)/1600);break;
   case 1: // flute with an independent sixth-partial envelope
    dyn=(h==5?12.f:h==3||h==7?6.f:h==1?2.f:1.3f)*(grow-.54f)+(h==5?5.f:1.f)*airChange;
    form=(h==5?3.f*attack:0.f)-(h>1&&h%2==0?2.f:0.f);break;
   case 2:case 6: // moving cutoff, strong low-mid stack
    dyn=10*log10f((1+powf(f/(id==2?5300:7100),4.f))/(1+powf(f/(1700+(id==2?5400:7850)*blow),4.f)));
    form=attack*par[33]*bell((f-2400)/1700)*5.f;
    if(id==2 && k>=4)form+=2.05f+2.9f*par[34]*sinf(6.2831853f*takeAge*6.6f+.36f*h);break;
   case 3:case 7: // narrow pulse, high register and tongue respond separately
    dyn=expn*(id==3?.61f:1.45f)*bright+airChange*(h%2?3.5f:-.6f);
    if(id==3 && k>3)dyn+=4.f*min(0.f,airChange);
    form=par[33]*attack*(h%2?4.5f:1.f)+min(0.f,76-pitch)*bright*.045f;break;
   case 4: // legato lead, upper partials follow the slow envelope
    dyn=bright*(wind-.53f)*3.1f+3.8f*(grow-pressure)*bell((f-2800)/1450);
    form=1.4f*bell((f-1450)/880);break;
   case 5: // open core, stable pitch, edge at high pressure
    dyn=(blow-.59f)*2.8f*bell((f-4850)/2400)+airChange*1.55f*bright;
    if(k>=5)dyn+=1.1f-(wind-.58f)*4.5f;
    form=.78f*bell((f-3100)/1800);break;
   case 8:{ // moving reed formants and a notch follow absolute frequency
    float r=1270.f+540.f*wind+190.f*airChange;
    float opening=sat((wind-.47f)*2.6f+.74f*jaw+.18f*airChange);
    dyn=1.6f*bell((f-r)/360)+opening*(6.f*bell((f-2340)/355)+9.4f*bell((f-4120)/620)+5.6f*bell((f-5200)/780))-2.4f*bell((f-3150)/260);
    form=attack*par[33]*bell((f-2450)/1550)*3.f;break;}
   }
   static const float balance[]={2.25f,3.7f,4.4f,1.98f,3.88f,2.6f,.85f,2.5f,1.82f,2.25f};
   float compensate=balance[id]*min(1.f,bright*.52f);
   if((id==0||id==9)&&k==2)compensate+=1.65f;
   if(id==2&&k==3)compensate+=.85f;
   if(id==8&&k==2)compensate-=1.65f;
   if(id==4&&k>3)dyn+=1.6f-(wind-.56f)*11.f;
   db+=compensate+dyn*drive+form+min(0.f,pressure-.32f)*10*bright;
   db+=mov(0)*motion/2200.f;
   float x=at(4),y=at(5),scale=1.f/sqrtf(max(.05f,x*x+y*y));
   float angle=mov(1)*motion/20000.f;
   float ca=cosf(angle)*scale,sa=sinf(angle)*scale;
   px=x*ca-y*sa;py=-(y*ca+x*sa);
   dx=mov(2)*pan/23500.f;dy=mov(3)*pan/23500.f;
  }
  db+=min(.5f,par[1]-.5f)*8.2f*log2f(float(k))+(par[10]-.5f)*6.f*bell((f-3050.f)/1350.f);
  float mag=exp2f(.1660964f*min(10.f,db))*sat((sr*.465f-f)/(.05f*sr))*sat((17700.f-f)/2700.f);
  goal[h]={px*mag,py*mag,(px*dx+py*dy)*mag,(py*dx-px*dy)*mag};
  power+=mag*mag;
 }
 float scale=.345f/sqrtf(max(1.f,power));
 for(auto &w:goal){w.c*=scale;w.s*=scale;w.lc*=scale;w.ls*=scale;}
}
float wave4(int id,const float* par,float hz,float attack){
 float c=cos(tau*phase),s=sin(tau*phase),x=c,y=s,out=0;
 const float smooth=min(1.f,1080.f/sr);
 float body=par[31],pair=par[35],edge=par[33],side=0;
 for(int h=0;h<32;h++){
  Pair4 &v=tone[h],&g=goal[h];
  v.c+=(g.c-v.c)*smooth;v.s+=(g.s-v.s)*smooth;
  v.lc+=(g.lc-v.lc)*smooth;v.ls+=(g.ls-v.ls)*smooth;
  out+=v.c*x+v.s*y;side+=v.lc*x+v.ls*y;
  float next=x*c-y*s;y=y*c+x*s;x=next;
 }
 float core=0;
 float second=sat((sr*.44f-2*hz)/2500.f),third=sat((sr*.44f-3*hz)/2500.f);
 float sin2=2*s*c*second,cos2=(c*c-s*s)*second;
 float y3=(sin2*c+cos2*s)*third,x3=(cos2*c-sin2*s)*third;
 float b=sin(tau*ensemble),a=cos(tau*ensemble),d=cos(tau*chorus),l=sin(tau*chorus);
 float chord=a,other=d;
 switch(id){
 case 0:case 9:{
  float bow=.6f+.4f*wind;
  core=.13f*c-.057f*bow*cos2-.034f*bow*sin2-.029f*x3;
  // Mild asymmetry at the knee, bounded for upper notes.
  float z=out*(1.5f+.8f*pressure);
  core+=sat((5400.f-hz)/3200.f)*.052f*(tanhf(z+.18f)-.17808f);
  chord=a-.28f*(2*a*b)*second;other=d+.21f*(2*d*l)*second;break;}
 case 1:{
  float bell6=sat((sr*.44f-6*hz)/3500.f);
  float metal=sin(tau*6*ensemble+.38*sin(tau*chorus)*sat((sr*.44f-8*hz)/3500.f));
  core=.141f*c-.023f*cos2+.049f*bell6*metal*(.35f+.8f*grow)*par[32];
  chord=.78f*a;other=.78f*d;break;}
 case 2:case 6:
  core=.125f*c-.077f*cos2+.037f*x3;
  chord=a-.54f*(a*a-b*b)*second+.33f*(4*a*a*a-3*a)*third;
  other=d-.5f*(d*d-l*l)*second+.29f*(4*d*d*d-3*d)*third;break;
 case 3:case 7:
  core=.126f*c-.059f*cos2+.055f*sin2+.032f*y3;
  chord=a+.43f*(2*a*b)*second;other=d+.36f*(2*d*l)*second;break;
 case 4:
  core=.132f*c+.056f*cos2-.035f*y3;
  chord=a+.34f*(a*a-b*b)*second;other=d+.34f*(d*d-l*l)*second;break;
 case 5:
  core=.113f*c+.061f*cos2-.04f*sin2-.033f*y3;
  chord=a+.4f*(a*a-b*b)*second;other=d-.28f*(2*d*l)*second;break;
 case 8:
  core=.088f*c+.09f*(tone[1].c*cos2+tone[1].s*sin2)*4+.052f*(tone[2].c*x3+tone[2].s*y3)*4;
  chord=.63f*a+.35f*(a*a-b*b)*second;other=.63f*d+.35f*(d*d-l*l)*second;break;
 default:core=.12f*s;
 }
 float spread=pair*(.063f+.036f*wind);
 drySide=(side+.49f*spread*(chord-other))*amp;
 return (out+body*core+spread*(chord+other))*(1-.16f*body)*(1+edge*attack*.19f);
}
