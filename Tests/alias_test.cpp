#include "../Source/LilaDSP.h"
#include <iostream>
#include <complex>
#include <chrono>
using namespace lila;
int main(){
 constexpr int N=4800;
 for(int q=0;q<5;q++){
  Oversample o;o.prepare(1<<q);float pk=0,red=0;
  std::array<double,2> re{},im{};
  for(int i=0;i<N+4800;i++){
   float x=1.8f*std::sin(2*pi*7000.f*i/48000.f);
   float y=o.process(x,[](float v){return clip(v,.8f,.25f,2);},pk,red);
   if(i<4800)continue;
   for(int b=0;b<2;b++){double freq=b==0?13000:1000;double angle=2*3.141592653589793*freq*(i-4800)/48000;re[b]+=y*std::cos(angle);im[b]-=y*std::sin(angle);}
  }
  double energy=0;for(int b=0;b<2;b++)energy+=4*(re[b]*re[b]+im[b]*im[b])/(N*N);
  std::cout<<(1<<q)<<"x alias components (13k+1k, dBFS RSS): "<<10*std::log10(std::max(energy,1e-20))<<"\n";
 }
 for(int q=0;q<5;q++){
  Engine e;e.prepare(48000);Settings s;s.quality=q;s.drive=4;float checksum=0;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<48000;i++){if(i%256==0)e.begin(s);float a=std::sin(2*pi*1000*i/48000),b=a;e.process(a,b,s);checksum+=std::abs(a);}
  auto end=std::chrono::steady_clock::now();
  std::cout<<(1<<q)<<"x native core processed 1s stereo in "<<std::chrono::duration<double,std::milli>(end-start).count()<<" ms (checksum "<<checksum<<")\n";
 }
}
