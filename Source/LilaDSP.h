#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
namespace lila {
constexpr float pi=3.14159265358979323846f;
inline float db(float v){return std::pow(10.f,v/20.f);}
inline float ampDb(float v){return 20.f*std::log10(std::max(1.e-8f,std::abs(v)));}
inline float clamp(float x,float a,float b){return std::min(b,std::max(a,x));}
inline float clean(float x){return std::isfinite(x)?clamp(x,-64.f,64.f):0.f;}
struct Settings{
 float drive=0,shape=.25f,ceiling=-1,punch=0,body=0,comp=0,width=0,clarity=0,mix=1,output=0;
 float bassFreq=110, crossLow=180,crossHigh=3000, smoothFreq=3400, attack=12, release=110;
 int mode=0,quality=2; bool guard=false,delta=false,bypass=false,match=false;
};
// A monotonic C1 knee: width is the interval between linear and saturated sections.
// All modes have unity slope at small signal; the hard mode always has a sharp knee.
inline float clip(float x,float ceiling,float shape,int mode){
 if(ceiling<=0)return 0;
 const float u=std::abs(x)/ceiling;
 float k=0;
 switch(mode){
  case 0:k=.035f+.32f*shape;break;
  case 1:k=.19f+.72f*shape;break;
  case 2:k=0;break;
  case 3:k=.08f+.36f*shape;break;
  default:k=.06f;break;
 }
 float y;
 if(k<1.e-5f)y=std::min(u,1.f);
 else if(mode==3){
  // Earlier saturation with an intentionally denser knee, still monotonic and bounded.
  float a=1-k,b=1+k*.5f;
  if(u<=a)y=u;
  else if(u>=b)y=1;
  else {float t=(u-a)/(b-a);y=a+k*(1-std::pow(1-t,1.5f));}
 }else{
  float a=1-k,b=1+k;
  if(u<=a)y=u;
  else if(u>=b)y=1;
  else {float t=(u-a)/(b-a);y=a+k*(2*t-t*t);}
 }
 return std::copysign(ceiling*std::min(y,1.f),x);
}
struct Pole{
 float z=0;
 float process(float x,float a){z+=a*(x-z);return z;}
 void reset(){z=0;}
};
inline float coeff(float hz,float rate){return 1-std::exp(-2*pi*hz/rate);}
inline float timeCoeff(float ms,float rate){return 1-std::exp(-1.f/(std::max(.1f,ms)*.001f*rate));}
struct Env{
 float v=0;
 float process(float x,float a,float r){v+=(x>v?a:r)*(x-v);return v;}
};
struct Delay {
 static constexpr int capacity=128;
 std::array<float,capacity> data{}; int pos=0;
 float process(float x,int delay){
  data[pos]=x;float y=data[(pos+capacity-delay)%capacity];pos=(pos+1)%capacity;return y;
 }
 void reset(){data.fill(0);pos=0;}
};
// Fixed base-rate latency for all factors. Windowed-sinc interpolation and anti-alias filtering.
// Filtering coefficients are calculated only at setup.
struct Oversample{
 static constexpr int D=12, latency=D*2,maxF=16, maxN=2*D*maxF+1,baseN=2*D+1;
 int f=1,n=1,wp=0,bp=0;
 std::array<float,maxN> h{},hi{},out{};
 std::array<float,baseN> in{};
 Delay one;
 void prepare(int factor){
  f=factor;n=2*D*f+1;float sum=0;
  for(int i=0;i<n;i++){
   float x=float(i-D*f);float fc=.45f/f;
   float sinc=std::abs(x)<1.e-6f?2*fc:std::sin(2*pi*fc*x)/(pi*x);
   float a=2*pi*i/(n-1);
   float w=.42f-.5f*std::cos(a)+.08f*std::cos(2*a);
   h[i]=sinc*w;sum+=h[i];
  }
  for(int i=0;i<n;i++){h[i]/=sum;hi[i]=h[i]*f;}
  // Normalize each interpolation phase for unity DC gain.
  for(int phase=0;phase<f;phase++){
   float s=0;for(int i=phase;i<n;i+=f)s+=hi[i];
   for(int i=phase;i<n;i+=f)hi[i]/=s;
  }
  reset();
 }
 void reset(){in.fill(0);out.fill(0);wp=bp=0;one.reset();}
 template<class Fn> float process(float x,Fn fn,float& peak,float& reduction){
  if(f==1){float y=fn(x);peak=std::max(peak,std::abs(y));reduction=std::max(reduction, std::max(0.f,std::abs(x)-std::abs(y)));return one.process(y,latency);}
  in[bp]=x;float y=0;
  for(int phase=0;phase<f;phase++){
   float up=0;int p=bp;
   for(int i=phase;i<n;i+=f){up+=hi[i]*in[p];if(--p<0)p=baseN-1;}
   float z=fn(up);peak=std::max(peak,std::abs(z));
   reduction=std::max(reduction,std::max(0.f,std::abs(up)-std::abs(z)));
   out[wp]=z;
   if(phase==0){int q=wp;for(int i=0;i<n;i++){y+=h[i]*out[q];if(--q<0)q=n-1;}}
   if(++wp==n)wp=0;
  }
  if(++bp==baseN)bp=0;
  return y;
 }
};
struct Meter{
 float inL=0,inR=0,outL=0,outR=0,truePeak=0,clipAmount=0,rms=0,lufs=-120,correlation=0;
};
// 4x reconstruction peak estimator. The result is an estimate rather than a certified BS.1770 measurement.
struct PeakEstimate{
 static constexpr int D=8,N=2*D+1,F=4;
 std::array<float,N> hist{};std::array<std::array<float,N>,F> taps{};int p=0;
 void prepare(){
  for(int k=0;k<F;k++){float sum=0;for(int j=0;j<N;j++){
   float x=float(j-D)+float(k)/F;
   float w=.5f+.5f*std::cos(pi*x/(D+1));
   taps[k][j]=(std::abs(x)<1e-6f?1.f:std::sin(pi*x)/(pi*x))*w;sum+=taps[k][j];
  }for(auto& t:taps[k])t/=sum;}hist.fill(0);p=0;
 }
 float process(float x){hist[p]=x;float peak=std::abs(x);
  for(auto& phase:taps){float y=0;int q=p;for(float t:phase){y+=t*hist[q];if(--q<0)q=N-1;}peak=std::max(peak,std::abs(y));}
  if(++p==N)p=0;
  return peak;
 }
};
struct Biquad{
 float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 float process(float x){float y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
 void highpass(float hz,float Q,float sr){float w=2*pi*hz/sr,c=std::cos(w),s=std::sin(w),a=s/(2*Q),n=1+a;b0=(1+c)/(2*n);b1=-(1+c)/n;b2=b0;a1=-2*c/n;a2=(1-a)/n;z1=z2=0;}
 void shelf(float hz,float gain,float sr){float A=std::pow(10.f,gain/40),w=2*pi*hz/sr,c=std::cos(w),s=std::sin(w),b=std::sqrt(2*A)*s;
 float n=(A+1)-(A-1)*c+b;b0=A*((A+1)+(A-1)*c+b)/n;b1=-2*A*((A-1)+(A+1)*c)/n;b2=A*((A+1)+(A-1)*c-b)/n;a1=2*((A-1)-(A+1)*c)/n;a2=((A+1)-(A-1)*c-b)/n;z1=z2=0;}
};
class Engine {
 float sr=48000,smoothC=.005f;Settings s;bool first=true;int quality=2,mode=0;
 std::array<std::array<Oversample,2>,5> os;
 std::array<Delay,2> dry;
 std::array<PeakEstimate,2> tp;
 std::array<Pole,2> lo,hi,bodyLo,clarityLo;
 Pole sideLow;
 std::array<Env,3> band;
 Env punchFast,punchSlow,harsh,bodyEnv,matchIn,matchOut;
 std::array<Biquad,2> kHigh,kShelf;
 float weight=0,corXY=0,corXX=0,corYY=0,guardGain=1,transition=1,modeBlend=1;int lastMode=0;
 float bypassMix=0,deltaMix=0,matchGain=1;
 Meter meters{};
 static void sm(float& x,float y,float a){x+=a*(y-x);}
public:
 static constexpr int latency=Oversample::latency;
 void prepare(float sampleRate){
  sr=std::max(8000.f,sampleRate);smoothC=timeCoeff(15,sr);
  for(int q=0;q<5;q++)for(auto& ch:os[q])ch.prepare(1<<q);
  for(auto& d:dry)d.reset();
  for(auto& t:tp)t.prepare();
  for(auto& p:lo)p.reset();
  for(auto& p:hi)p.reset();
  for(auto& p:bodyLo)p.reset();
  for(auto& p:clarityLo)p.reset();
  sideLow.reset();
  band={};punchFast={};punchSlow={};harsh={};bodyEnv={};matchIn={};matchOut={};
  for(int i=0;i<2;i++){kHigh[i].highpass(38.1f,.5003f,sr);kShelf[i].shelf(1681.97f,4.f,sr);}
  weight=corXY=corXX=corYY=0;guardGain=transition=modeBlend=matchGain=1;bypassMix=deltaMix=0;first=true;
 }
 void begin(const Settings& t){
  int q=std::clamp(t.quality,0,4);
  if(first){s=t;quality=q;mode=lastMode=t.mode;bypassMix=t.bypass?1.f:0.f;deltaMix=t.delta?1.f:0.f;first=false;}
  if(q!=quality){quality=q;for(auto& ch:os[q])ch.reset();transition=0;}
  if(t.mode!=mode){lastMode=mode;mode=t.mode;modeBlend=0;}
  meters={};
 }
 static float linked(float a,float b){return std::max(std::abs(a),std::abs(b));}
 void process(float& left,float& right,const Settings& t,bool mono=false){
  sm(s.drive,t.drive,smoothC);sm(s.shape,t.shape,smoothC);sm(s.ceiling,t.ceiling,smoothC);
  sm(s.punch,t.punch,smoothC);sm(s.body,t.body,smoothC);sm(s.comp,t.comp,smoothC);sm(s.width,t.width,smoothC);
  sm(s.clarity,t.clarity,smoothC);sm(s.mix,t.mix,smoothC);sm(s.output,t.output,smoothC);
  sm(s.bassFreq,t.bassFreq,smoothC);sm(s.crossLow,t.crossLow,smoothC);sm(s.crossHigh,t.crossHigh,smoothC);
  sm(s.smoothFreq,t.smoothFreq,smoothC);sm(s.attack,t.attack,smoothC);sm(s.release,t.release,smoothC);
  modeBlend=std::min(1.f,modeBlend+1.f/256);transition=std::min(1.f,transition+1.f/256);
  sm(bypassMix,t.bypass?1.f:0.f,smoothC);sm(deltaMix,t.delta?1.f:0.f,smoothC);
  float x[2]={clean(left),mono?clean(left):clean(right)};
  meters.inL=std::max(meters.inL,std::abs(x[0]));meters.inR=std::max(meters.inR,std::abs(x[1]));
  float dr[2]={dry[0].process(x[0],latency),dry[1].process(x[1],latency)};
  float aLo=coeff(s.crossLow,sr),aHi=coeff(s.crossHigh,sr);
  float bands[3][2];
  for(int ch=0;ch<2;ch++){float l=lo[ch].process(x[ch],aLo),h=x[ch]-hi[ch].process(x[ch],aHi);
   bands[0][ch]=l;bands[2][ch]=h;bands[1][ch]=x[ch]-l-h;}
  float ca=timeCoeff(s.attack,sr),cr=timeCoeff(s.release,sr);
  for(int b=0;b<3;b++){
   float e=band[b].process(linked(bands[b][0],bands[b][1]),ca,cr);
   float level=ampDb(e);
   float down=std::max(0.f,level+16.f)*-.36f;
   float up=(e<.0005f?0.f:clamp((-25.f-level)*.16f,0,5))*(b==2?.5f:1.f);
   float g=db(s.comp*(down+up));
   for(int ch=0;ch<2;ch++)bands[b][ch]*=g;
  }
  for(int ch=0;ch<2;ch++)x[ch]=bands[0][ch]+bands[1][ch]+bands[2][ch];
  float v=linked(x[0],x[1]),fast=punchFast.process(v,timeCoeff(1.5f,sr),timeCoeff(30,sr));
  float slow=punchSlow.process(v,timeCoeff(25,sr),timeCoeff(100,sr));
  float p=1+s.punch*.45f*clamp((fast-slow)/(slow+.025f),0,1);
  for(auto& z:x)z*=p;
  float mid=(x[0]+x[1])*.5f,side=(x[0]-x[1])*.5f;
  float lowSide=sideLow.process(side,coeff(s.bassFreq,sr));
  side=side+s.width*(.55f*(side-lowSide)-.85f*lowSide);
  if(!mono){x[0]=mid+side;x[1]=mid-side;}
  float bass[2];for(int ch=0;ch<2;ch++)bass[ch]=bodyLo[ch].process(x[ch],coeff(s.bassFreq,sr));
  float be=bodyEnv.process(linked(bass[0],bass[1]),timeCoeff(7,sr),timeCoeff(95,sr));
  float trim=db(-s.body*4.f*clamp((be-.08f)/.5f,0,1));
  for(int ch=0;ch<2;ch++)x[ch]=bass[ch]+(x[ch]-bass[ch])*trim;
  float top[2];for(int ch=0;ch<2;ch++)top[ch]=x[ch]-clarityLo[ch].process(x[ch],coeff(s.smoothFreq,sr));
  float he=harsh.process(linked(top[0],top[1]),timeCoeff(3,sr),timeCoeff(65,sr));
  float hg=db(-s.clarity*6.f*clamp((he-.025f)/.32f,0,1));
  for(int ch=0;ch<2;ch++)x[ch]+=top[ch]*(hg-1);
  float ceiling=db(s.ceiling),drive=db(s.drive),outGain=db(s.output);
  float wet[2],pk=0,reduction=0;
  for(int ch=0;ch<2;ch++){
   wet[ch]=os[quality][ch].process(x[ch]*drive,[&](float z){
    float now=clip(z,ceiling,s.shape,mode);
    if(modeBlend<1)return clip(z,ceiling,s.shape,lastMode)*(1-modeBlend)+now*modeBlend;
    return now;
   },pk,reduction)*outGain;
   wet[ch]=dr[ch]+transition*(wet[ch]-dr[ch]);
  }
  meters.clipAmount=std::max(meters.clipAmount,reduction);
  float ia=matchIn.process((dr[0]*dr[0]+dr[1]*dr[1])*.5f,timeCoeff(350,sr),timeCoeff(350,sr));
  float oa=matchOut.process((wet[0]*wet[0]+wet[1]*wet[1])*.5f,timeCoeff(350,sr),timeCoeff(350,sr));
  float target=t.match&&ia>1e-8f&&oa>1e-8f?clamp(std::sqrt(ia/oa),.25f,4.f):1.f;sm(matchGain,target,timeCoeff(300,sr));
  for(int ch=0;ch<2;ch++)wet[ch]=dr[ch]+s.mix*(wet[ch]*matchGain-dr[ch]);
  // Optional linked sample-peak guard, with conservative 0.8 dB headroom. Not certified true-peak limiting.
  float maxP=linked(wet[0],wet[1]),limit=ceiling*db(-.8f);
  float guardTarget=t.guard&&maxP>limit?limit/maxP:1.f;
  if(guardTarget<guardGain)guardGain=guardTarget;else sm(guardGain,guardTarget,timeCoeff(45,sr));
  for(int ch=0;ch<2;ch++){
   wet[ch]*=guardGain;
   float y=wet[ch]*(1-deltaMix)+(dr[ch]-wet[ch])*deltaMix;
   wet[ch]=clean(y+(dr[ch]-y)*bypassMix);
  }
  left=wet[0];right=mono?wet[0]:wet[1];
  meters.outL=std::max(meters.outL,std::abs(left));meters.outR=std::max(meters.outR,std::abs(right));
  meters.truePeak=std::max(meters.truePeak,std::max(tp[0].process(left),tp[1].process(right)));
  float kl=kHigh[0].process(kShelf[0].process(left)),kr=kHigh[1].process(kShelf[1].process(right));
  float energy=kl*kl+(mono?0:kr*kr);
  sm(weight,energy,timeCoeff(3000,sr));meters.lufs=-.691f+10*std::log10(std::max(weight,1e-12f));
  float meterC=timeCoeff(400,sr);sm(corXY,left*right,meterC);sm(corXX,left*left,meterC);sm(corYY,right*right,meterC);
  meters.correlation=clamp(corXY/std::sqrt(std::max(1e-14f,corXX*corYY)),-1,1);
  meters.rms=std::sqrt(std::max(0.f,ia));
 }
 const Meter& meter()const{return meters;}
};
}
