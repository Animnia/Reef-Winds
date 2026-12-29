#include "../src/Winds4.cpp"
#include <cassert>
#include <memory>
#include <fstream>
#include <iostream>
#include <tuple>
using namespace std;
int main(){
 auto ins=make_unique<Reef>();auto &a=*ins;
 float left[2048],right[2048];float *o[]={left,right};
 auto render=[&](int n){a.audio(o,n,false);float sum=0;for(int i=0;i<n;i++){assert(isfinite(left[i])&&isfinite(right[i]));sum+=left[i]*left[i];}return sqrtf(sum/n);};
 auto on=[&](int k){a.event({0,144,k,127});};
 auto off=[&](int k){a.event({0,144,k,0});};
 auto breath=[&](int v){a.event({0,176,2,v});};
 for(auto rate:{44100,48000,96000}){
  a.sr=rate;
  for(int id=0;id<10;id++){
   a.silence(true);a.apply(id);
   assert(a.p[2]==0 && a.p[17]==0);
   // observed: note A, note B, late duplicate A, duplicate B, both A offs
   for(auto key:{73,81,83}){
    breath(0);on(key);breath(72);render(rate/500);
    on(key+1);breath(127);on(key);on(key+1);off(key);off(key);
    assert(a.note==key+1&&a.pitch==key+1);
    assert(render(rate/60)>.018f);off(key+1);off(key+1);breath(0);render(rate/70);assert(a.note==-1&&a.amp<.0001);
   }
   // repeated-key kick with a delayed duplicate release, CC2 arrives after it
   a.silence(true);breath(0);on(83);off(83);render(rate/250);
   on(83);on(83);off(83);breath(1);render(rate/300);breath(17);breath(99);
   assert(a.note==83&&render(rate/60)>.02f);off(83);breath(0);
   a.silence(true);breath(0);breath(127);render(rate/100);assert(a.note==-1&&a.amp==0);
   // key priority: release last key, then release first; panic must mute delay lines too
   on(71);render(1024);on(73);render(1024);off(73);assert(a.note==71&&a.glide==0);
   off(71);assert(a.note==-1);a.event({0,176,120,0});assert(render(1024)==0);
   // 40 fast same-key tongued notes and 80 alternating notes per voice
   for(int i=0;i<40;i++){
    breath(0);on(74);on(74);breath(127);render(rate/60);
    assert(a.note==74 && render(256)>.016f);off(74);off(74);breath(0);render(rate/100);
    assert(a.note==-1 && a.amp<.0003f);
   }
   on(71);breath(120);render(rate/60);
   for(int i=0;i<80;i++){
    int k=i%2?71:73;
    on(k);on(k);off(144-k);off(144-k);render(2);
    assert(a.glide==0&&a.pitch==k&&a.note==k);
    assert(render(rate/60)>.025f);
   }
   a.p[2]=.5f;on(73);render(10);assert(a.glide>0&&a.pitch>71&&a.pitch<73);
   a.event({0,176,123,0});assert(a.note==-1&&a.countKeys==0);
   breath(0);breath(127);assert(a.note==-1);
   // no new Note On between tongue attacks
   on(75);render(rate/60);breath(0);render(rate/100);assert(a.amp<.0003f);
   breath(127);assert(a.gesture==0&&render(rate/60)>.018f);
  }
 }
 puts("10 patches x 3 rates: 1200 attacks, 2400 trill changes, overlaps, duplicates, CC2 retrigger, deliberate glide and panic OK");
}
