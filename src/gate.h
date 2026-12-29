// Mono priority for real legato, and zero-breath re-articulation for controllers that
// keep one MIDI note depressed across several tongues. No pitch is inferred from CC alone.
uint64_t clockSamples=1, lastStart=0, lastStop=0, lastPress[128]{};
uint64_t riseAt=0, candidateTime=0;
int candidate=-1;
int stopped=-1,keys[128]{},countKeys=0;
float velocities[128]{};
bool dryGate=false, guard=false, gateChanged=false, backToBack=false;
int retrigSamples=0;
bool recent(uint64_t stamp,float ms)const{
 return stamp>0 && clockSamples-stamp<=uint64_t(sr*.001f*ms);
}
void silence(bool hard){
 note=-1;glide=0;rest=999999;stopped=-1;
 countKeys=0;guard=dryGate=backToBack=false;
 lastStart=lastStop=riseAt=candidateTime=0;candidate=-1;retrigSamples=0;
 memset(lastPress,0,sizeof(lastPress));
 if(hard){
  amp=0;pressure=wind=grow=0;drySide=echol=echor=0;
  // Reset delay lines logically instead of clearing megabytes in the audio callback.
  validDelay=0;
 }
}
int validDelay=0;
void removeKey(int k){
 for(int i=countKeys-1;i>=0;i--)if(keys[i]==k){
  for(int l=i+1;l<countKeys;l++)keys[l-1]=keys[l];
  --countKeys;return;
 }
}
void startVoice(int k,bool tied){
 const bool quick=recent(lastStart,135.f);
 backToBack=quick;
 if(!tied && amp>.016f)retrigSamples=max(1,int(sr*.00125f));
 else retrigSamples=0;
 if(!tied && amp<.001f)phase=0;
 articulate(tied,k);
 if(tied && p[2]>.001f){
  // Deliberate portamento remains available. A zero setting is sample-accurate.
  glide=max(1,int(sr*.320f*p[2]*p[2]));step=(k-pitch)/glide;
 }else{pitch=float(k);glide=0;step=0;}
 if(!tied){age=0;lfo=0;}
 note=k;rest=0;vel=velocities[k];lastStart=clockSamples;gateChanged=true;
 if(meter){meter[9]=k;if(tied)meter[12]++;}
}
void onKey(int k,int value){
 candidate=-1;
 // Merge the simultaneous channel-rack and MIDI-port copies, but never eat a genuine
 // note that has been released in between.
 if(recent(lastPress[k],14)){
  for(int i=0;i<countKeys;++i)if(keys[i]==k){
   if(note==k)guard=true;
   if(meter)meter[18]++;return;
  }
 }
 bool again=note==k;
 bool tied=!again && !dryGate && (note>=0 || (stopped!=k && recent(lastStop,4) && amp>.012f));
 guard=again || (stopped==k && recent(lastStop,12)) || recent(lastPress[k],15);
 removeKey(k);keys[countKeys++]=k;
 lastPress[k]=clockSamples;velocities[k]=value/127.f;
 if(dryGate && breath>.015f)dryGate=false;
 startVoice(k,tied);
 if(meter)meter[1]++;
}
void offKey(int k){
 if(meter)meter[2]++;
 // A doubled old Note Off can arrive immediately AFTER a same-key reattack.
 // Do not suppress a normal release or a panic. Only protect a confirmed rapid
 // reattack in its first milliseconds, while the air stream is still open.
 if(k==note && guard && recent(lastPress[k],9) && countKeys==1){
  if(cc && recent(riseAt,14) && breath>.035f && !dryGate){
   guard=false;if(meter)meter[19]++;return;
  }
  if(breath<=.035f){candidate=k;candidateTime=clockSamples;}
 }
 removeKey(k);
 if(k!=note)return;
 lastStop=clockSamples;stopped=k;guard=false;glide=0;
 if(countKeys>0){
  startVoice(keys[countKeys-1],!dryGate);
  if(meter)meter[20]++;
 }else{
  note=-1;rest=0;retrigSamples=0;
 }
}
void air(int value){
 float prev=breath;breath=value/127.f;
 if(value<=1 && prev>.008f){
  dryGate=true;guard=false;glide=0;
  if(note>=0){countKeys=1;keys[0]=note;}
 }
 if(value>=4 && prev<4.f/127.f)riseAt=clockSamples;
 // A short ON/OFF/ON burst can be delivered as ON/ON/OFF by the two
 // FL paths, before the first nonzero breath controller in this tongue.
 if(cc && value>=4 && note<0 && candidate>=0 && recent(candidateTime,22) &&
    recent(lastPress[candidate],27) && recent(riseAt,3)){
  int k=candidate;candidate=-1;dryGate=false;
  countKeys=1;keys[0]=k;
  startVoice(k,false);
  if(meter)meter[19]++;
 }
 if(value>=4 && dryGate){
  dryGate=false;
  if(note>=0 && !recent(lastPress[note],5)){
   startVoice(note,false);
   if(meter)meter[21]++;
  }
 }
}
void event(Hit h){
 int s=h.s&240,a=h.a,b=h.b;
 if(s==144&&b)onKey(a,b);
 else if(s==128||s==144)offKey(a);
 else if(s==176&&a==2){cc=true;air(b);if(meter){meter[3]++;meter[6]=b;}}
 else if(s==208){if(!cc){at=true;air(a);}if(meter)meter[10]++;}
 else if(s==176&&a==1){bite=sat((b-16)/111.f);if(meter){meter[4]++;meter[7]=b;}}
 else if(s==224){bend=(a+128*b-8192)/8192.f;if(meter){meter[5]++;meter[8]=a+128*b;}}
 else if(s==176&&(a==123||a==120))silence(a==120);
 else if(s==176&&a==121){bite=bend=breath=0;cc=at=dryGate=guard=false;}
}
