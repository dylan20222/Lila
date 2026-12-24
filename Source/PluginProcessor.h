#pragma once
#include <JuceHeader.h>
#include "LilaDSP.h"
class LilaProcessor final : public juce::AudioProcessor {
public:
 using State=juce::AudioProcessorValueTreeState;
 LilaProcessor();
 ~LilaProcessor() override=default;
 void prepareToPlay(double,int) override;
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override{return true;}
 const juce::String getName() const override{return "Lila";}
 bool acceptsMidi() const override{return false;}
 bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0;}
 int getNumPrograms() override{return 1;}
 int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{}
 const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*,int) override;
 State state;
 static State::ParameterLayout layout();
 struct Preset { const char* name; int mode; float drive,shape,ceiling,punch,body,comp,width,clarity;};
 static const std::array<Preset,16> presets;
 void applyPreset(int);
 static constexpr int scopeSize=512;
 struct ScopePoint {std::atomic<float> in{0},out{0};};
 std::array<ScopePoint,scopeSize> scope;
 std::atomic<unsigned> scopeHead{0};
 struct Readouts{std::atomic<float> inL{0},inR{0},outL{0},outR{0},truePeak{0},clip{0},lufs{-120},corr{0};} readouts;
private:
 lila::Engine engine;
 unsigned scopePos=0;int counter=0,samplesPerPoint=192;
 float scopeIn=0,scopeOut=0;
 lila::Settings settings()const;
 void process(juce::AudioBuffer<float>&,bool);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LilaProcessor)
};
