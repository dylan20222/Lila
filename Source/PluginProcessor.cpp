#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;
LilaProcessor::LilaProcessor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)),state(*this,nullptr,"LILA_STATE",layout()){}
LilaProcessor::State::ParameterLayout LilaProcessor::layout(){
 State::ParameterLayout p;
 auto f=[&](const char* id,const char* n,float lo,float hi,float step,float df){
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},n,NormalisableRange<float>(lo,hi,step),df));};
 auto b=[&](const char* id,const char* n,bool df){p.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},n,df));};
 auto c=[&](const char* id,const char* n,StringArray a,int d){p.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},n,a,d));};
 f("drive","Drive",-12,24,.1f,0);f("shape","Shape",0,100,1,25);f("ceiling","Ceiling",-12,0,.1f,-1);
 f("punch","Punch",0,100,1,0);f("body","Body",0,100,1,0);f("comp","Comp",0,100,1,0);f("width","Width",0,100,1,0);f("clarity","Clarity",0,100,1,0);
 f("mix","Mix",0,100,1,100);f("output","Output",-12,6,.1f,0);
 f("bassFreq","Bass focus",45,250,1,110);f("low","Low crossover",70,400,1,180);f("high","High crossover",1500,8000,1,3000);
 f("smoothFreq","Clarity frequency",1500,10000,1,3400);f("attack","Comp attack",1,80,.1f,12);f("release","Comp release",20,600,1,110);
 c("mode","Clip mode",{"Clean","Soft","Hard","Rage"},0);c("quality","Oversampling",{"1x","2x","4x HQ","8x","16x"},2);
 b("guard","Peak guard",false);b("delta","Delta monitor",false);b("bypass","Bypass",false);b("match","Level match",false);
 return p;
}
const std::array<LilaProcessor::Preset,16> LilaProcessor::presets{{
 {"Clean Master",0,0,25,-1,0,0,0,0,0},
 {"Lift",0,2.5f,22,-1,8,10,8,5,5},
 {"Polish",1,1.5f,33,-1,0,6,18,12,17},
 {"Pressure",0,5,35,-.8f,12,22,10,5,12},
 {"Silk",1,2.2f,69,-1.2f,0,14,15,9,22},
 {"Open",0,1.2f,20,-1,4,10,7,30,3},
 {"Weight",1,3.2f,22,-1,13,55,8,3,6},
 {"Knock",2,4.2f,0,-.8f,35,24,9,0,8},
 {"Snap",0,3.5f,12,-1,45,6,8,0,0},
 {"Heat",3,4.5f,35,-1,8,25,5,3,24},
 {"Riot",3,7.2f,67,-.6f,22,42,18,7,35},
 {"Rush",3,5.2f,15,-1,40,16,0,18,15},
 {"Dense",1,6.4f,51,-1,0,35,33,8,24},
 {"Bounce",0,3.8f,25,-1,25,30,15,16,2},
 {"Glow",1,1.6f,80,-1.4f,0,10,20,26,11},
 {"Final",0,1,17,-1,0,0,0,0,4}
}};
void LilaProcessor::applyPreset(int i){
 if(i<0||i>=(int)presets.size())return;
 auto a=presets[(size_t)i];
 auto set=[&](const char* id,float v){if(auto* p=state.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();}};
 set("mode",(float)a.mode);set("drive",a.drive);set("shape",a.shape);set("ceiling",a.ceiling);
 set("punch",a.punch);set("body",a.body);set("comp",a.comp);set("width",a.width);set("clarity",a.clarity);
 set("mix",100);set("output",0);set("bassFreq",110);set("low",180);set("high",3000);set("smoothFreq",3400);set("attack",12);set("release",110);
 set("guard",0);set("delta",0);set("match",0);set("bypass",0);
}
lila::Settings LilaProcessor::settings()const{
 auto f=[&](const char* id){return state.getRawParameterValue(id)->load(std::memory_order_relaxed);};
 lila::Settings s;s.drive=f("drive");s.shape=f("shape")*.01f;s.ceiling=f("ceiling");
 s.punch=f("punch")*.01f;s.body=f("body")*.01f;s.comp=f("comp")*.01f;s.width=f("width")*.01f;s.clarity=f("clarity")*.01f;
 s.mix=f("mix")*.01f;s.output=f("output");s.bassFreq=f("bassFreq");s.crossLow=f("low");s.crossHigh=f("high");s.smoothFreq=f("smoothFreq");
 s.attack=f("attack");s.release=f("release");s.mode=(int)f("mode");s.quality=(int)f("quality");
 s.guard=f("guard")>.5f;s.delta=f("delta")>.5f;s.bypass=f("bypass")>.5f;s.match=f("match")>.5f;return s;
}
bool LilaProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
 auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
 return in==out&&(out==AudioChannelSet::mono()||out==AudioChannelSet::stereo());
}
void LilaProcessor::prepareToPlay(double sr,int){
 engine.prepare((float)sr);setLatencySamples(lila::Engine::latency);
 scopeHead.store(0);scopePos=0;counter=0;scopeIn=scopeOut=0;samplesPerPoint=std::max(1,(int)(sr/170.0));
 for(auto& pt:scope){pt.in.store(0);pt.out.store(0);}
}
void LilaProcessor::processBlock(AudioBuffer<float>& b,MidiBuffer&){process(b,false);}
void LilaProcessor::processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&){process(b,true);}
void LilaProcessor::process(AudioBuffer<float>& b,bool hostBypass){
 ScopedNoDenormals noDenormals;
 if(b.getNumChannels()==0)return;
 const bool mono=b.getNumChannels()==1;
 auto s=settings();s.bypass=s.bypass||hostBypass;engine.begin(s);
 auto* l=b.getWritePointer(0);auto* r=mono?nullptr:b.getWritePointer(1);
 for(int i=0;i<b.getNumSamples();i++){
  float left=l[i],right=mono?left:r[i];scopeIn=std::max(scopeIn,lila::Engine::linked(left,right));
  engine.process(left,right,s,mono);l[i]=left;if(r)r[i]=right;
  scopeOut=std::max(scopeOut,lila::Engine::linked(left,right));
  if(++counter>=samplesPerPoint){scope[scopePos].in.store(scopeIn,std::memory_order_relaxed);scope[scopePos].out.store(scopeOut,std::memory_order_relaxed);
   scopePos=(scopePos+1)%scopeSize;scopeHead.store(scopePos,std::memory_order_release);scopeIn=scopeOut=0;counter=0;}
 }
 for(int ch=2;ch<b.getNumChannels();ch++)b.clear(ch,0,b.getNumSamples());
 auto m=engine.meter();
 auto hold=[](std::atomic<float>& a,float v){float old=a.load(std::memory_order_relaxed);while(v>old&&!a.compare_exchange_weak(old,v,std::memory_order_relaxed)){};};
 hold(readouts.inL,m.inL);hold(readouts.inR,m.inR);hold(readouts.outL,m.outL);hold(readouts.outR,m.outR);hold(readouts.truePeak,m.truePeak);
 readouts.clip.store(m.clipAmount);readouts.lufs.store(m.lufs);readouts.corr.store(m.correlation);
}
void LilaProcessor::getStateInformation(MemoryBlock& d){if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,d);}
void LilaProcessor::setStateInformation(const void* data,int size){if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(state.state.getType()))state.replaceState(ValueTree::fromXml(*xml));}
AudioProcessorEditor* LilaProcessor::createEditor(){return new LilaEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new LilaProcessor();}
