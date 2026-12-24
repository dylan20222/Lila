#include "../Source/LilaDSP.h"
#include <iostream>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <vector>
using namespace lila;
int main(){
 for(int mode=0;mode<4;mode++)for(float shape:{0.f,.25f,1.f}){
 float prev=0;for(int i=0;i<40000;i++){float x=i*.0001f,y=clip(x,.8f,shape,mode);assert(std::isfinite(y)&&y<=.800001f&&y>=prev-1e-6f);assert(std::abs(clip(-x,.8f,shape,mode)+y)<1e-6f);prev=y;}}
 for(int q=0;q<5;q++){
 Oversample o;o.prepare(1<<q);float peak=0,r=0;std::vector<float> v;
 for(int i=0;i<400;i++)v.push_back(o.process(i==0?1.f:0.f,[](float x){return x;},peak,r));
 int idx=std::max_element(v.begin(),v.end())-v.begin();assert(idx==Oversample::latency);
 float dc=0;for(int i=0;i<1000;i++)dc=o.process(.25f,[](float x){return x;},peak,r);assert(std::abs(dc-.25f)<.001f);
 std::cout<<"factor "<<(1<<q)<<" impulse peak latency "<<idx<<" samples; DC "<<dc<<"\n";
 }
 for(float sr:{44100.f,48000.f,96000.f,192000.f})for(int q=0;q<5;q++){
 Engine e;e.prepare(sr);Settings s;s.quality=q;s.drive=12;s.body=.85f;s.comp=.6f;s.punch=.5f;s.width=.7f;s.clarity=.8f;s.guard=true;
 float max=0;for(int i=0;i<12000;i++){if(i%127==0)e.begin(s);float l=1.4f*std::sin(2*pi*53*i/sr)+.4f*std::sin(2*pi*5400*i/sr),r=l*.8f;e.process(l,r,s);assert(std::isfinite(l)&&std::isfinite(r));max=std::max(max,std::abs(l));}
 assert(max<=db(s.ceiling)*db(-.8f)+.002f);std::cout<<"stress "<<sr<<"Hz "<<(1<<q)<<"x guard peak "<<ampDb(max)<<" dBFS\n";
 }
 for(int q=0;q<5;q++){Engine e;e.prepare(48000);Settings s;s.quality=q;s.bypass=true;float max=0;int idx=-1;
 for(int i=0;i<300;i++){if(i%63==0)e.begin(s);float l=i==0?.5f:0,r=l;e.process(l,r,s);if(std::abs(l)>max){idx=i;max=std::abs(l);}}assert(idx==Engine::latency);}
 std::cout<<"All curve bounds, monotonicity, symmetry, fixed latency, DC, and stress tests passed.\n";
}
