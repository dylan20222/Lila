#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class LilaLook final : public juce::LookAndFeel_V4{
public:
 LilaLook();
 void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
 void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
 void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
 void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
};
class LilaEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit LilaEditor(LilaProcessor&);
 ~LilaEditor() override;
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
 using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
 using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
 struct Control{juce::Slider slider;juce::Label label;std::unique_ptr<SA> attach;};
 LilaProcessor& proc;LilaLook look;
 std::array<Control,3> knobs;
 std::array<Control,5> enhancements;
 std::array<Control,7> extras;
 Control mix;
 std::array<juce::TextButton,4> modes;
 juce::TextButton bypass{"POWER"},a{"A"},b{"B"},delta{"DELTA"},advanced{"ADVANCED"},guard{"GUARD"},match{"MATCH"},prev{"‹"},next{"›"};
 juce::ComboBox presets,quality;
 std::unique_ptr<BA> bypassAttach,deltaAttach,guardAttach,matchAttach;
 std::unique_ptr<CA> qualityAttach;
 juce::ValueTree ab[2];int activeAB=0;
 bool expanded=false;
 juce::Image grain;
 juce::Rectangle<int> scopeArea,knobArea,enhanceArea,footerArea,extraArea;
 std::array<float,LilaProcessor::scopeSize> scopeIn{},scopeOut{};
 float inL=0,inR=0,outL=0,outR=0,tp=0,lufs=-120,corr=0,clip=0;
 void timerCallback() override;
 void setup(Control&,const char*,const char*,const juce::String&,bool rotary);
 void toggleAdvanced();
 void selectAB(int);
 void drawScope(juce::Graphics&);
 void panel(juce::Graphics&,juce::Rectangle<float>,float);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LilaEditor)
};
