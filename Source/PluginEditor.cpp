#include "PluginEditor.h"
using namespace juce;
namespace {
const Colour ink(0xfff2e8f7),muted(0xffaa9ab5),lavender(0xffc99aeb),lavBright(0xffe8c6fa),dark(0xff17121c),line(0xff514259);
constexpr float pi=MathConstants<float>::pi;
String dbText(float p){return p<.000001f?String("-inf"):String(lila::ampDb(p),1);}
}
LilaLook::LilaLook(){
 setColour(Slider::textBoxTextColourId,ink);setColour(Slider::textBoxBackgroundColourId,Colour(0xff211923));setColour(Slider::textBoxOutlineColourId,line.withAlpha(.65f));
 setColour(TextButton::textColourOffId,muted);setColour(TextButton::textColourOnId,ink);
 setColour(ComboBox::textColourId,ink);setColour(ComboBox::backgroundColourId,Colour(0xff211923));
 setColour(ComboBox::outlineColourId,line);setColour(PopupMenu::backgroundColourId,Colour(0xff251d2a));
 setColour(PopupMenu::textColourId,ink);setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff825d9e));
 setColour(PopupMenu::highlightedTextColourId,Colours::white);setColour(Label::textColourId,ink);
}
void LilaLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider&){
 float size=(float)std::min(w,h)-9,rad=size*.5f,cx=x+w*.5f,cy=y+h*.5f;
 if(rad<8)return;
 float angle=start+pos*(end-start);
 for(int i=0;i<=25;i++){float an=start+(end-start)*i/25.f;
  Point<float> p(cx+std::sin(an)*(rad-1),cy-std::cos(an)*(rad-1));
  Point<float> q(cx+std::sin(an)*(rad-5),cy-std::cos(an)*(rad-5));
  g.setColour((an<=angle?lavender:muted).withAlpha(an<=angle?.65f:.3f));g.drawLine({p,q},1);}
 auto body=Rectangle<float>(cx-rad+9,cy-rad+9,(rad-9)*2,(rad-9)*2);
 g.setColour(Colours::black.withAlpha(.5f));g.fillEllipse(body.translated(0,4).expanded(2));
 g.setGradientFill(ColourGradient(Colour(0xff342b39),body.getTopLeft(),Colour(0xff1d1821),body.getBottomRight(),false));g.fillEllipse(body);
 g.setColour(Colour(0xff4a3c50));g.drawEllipse(body,1.1f);
 auto inner=body.reduced(5);g.setGradientFill(ColourGradient(Colour(0xff2a2330),inner.getTopLeft(),Colour(0xff201b24),inner.getBottomRight(),false));g.fillEllipse(inner);
 g.setColour(Colour(0xff38313c));g.drawEllipse(inner,1);
 Path track;track.addCentredArc(cx,cy,rad-7,rad-7,0,start,end,true);
 g.setColour(Colour(0xff42354a));g.strokePath(track,PathStrokeType(4,PathStrokeType::curved,PathStrokeType::rounded));
 if(pos>.001f){Path arc;arc.addCentredArc(cx,cy,rad-7,rad-7,0,start,angle,true);g.setColour(lavender);g.strokePath(arc,PathStrokeType(4,PathStrokeType::curved,PathStrokeType::rounded));}
 g.setColour(lavBright);g.drawLine(cx+std::sin(angle)*(rad-23),cy-std::cos(angle)*(rad-23),cx+std::sin(angle)*(rad-35),cy-std::cos(angle)*(rad-35),3.3f);
}
void LilaLook::drawLinearSlider(Graphics&g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider&){
 float cy=y+h*.5f,left=(float)x+1,right=(float)(x+w)-1;
 float px=juce::jlimit(left,right,pos);
 Rectangle<float> tr(left,cy-3,right-left,6);
 g.setColour(Colour(0xff120f16));g.fillRoundedRectangle(tr.expanded(1),4);
 g.setColour(Colour(0xff43364b));g.fillRoundedRectangle(tr,3);
 g.setGradientFill(ColourGradient(Colour(0xff9069ae),left,cy,lavBright,px+1,cy,false));
 g.fillRoundedRectangle({left,cy-3,std::max(0.f,px-left),6},3);
 g.setColour(Colours::black.withAlpha(.5f));g.fillEllipse(px-6,cy-5,14,14);
 g.setGradientFill(ColourGradient(lavBright,px,cy-7,Colour(0xff8f6aa5),px,cy+7,false));g.fillEllipse(px-7,cy-7,14,14);
 g.setColour(lavBright.withAlpha(.65f));g.drawEllipse(px-7,cy-7,14,14,.8f);
}
void LilaLook::drawButtonBackground(Graphics& g,Button& button,const Colour&,bool over,bool down){
 auto r=button.getLocalBounds().toFloat().reduced(.75f);bool on=button.getToggleState();float radius=7;
 Colour top=on?Colour(0xffad7acc):Colour(0xff32283a),bot=on?Colour(0xff74538d):Colour(0xff211a27);
 if(over){top=top.brighter(.12f);bot=bot.brighter(.08f);}if(down){top=top.darker(.15f);bot=bot.darker(.15f);}
 g.setColour(Colours::black.withAlpha(.32f));g.fillRoundedRectangle(r.translated(0,1),radius);
 g.setGradientFill(ColourGradient(top,0,r.getY(),bot,0,r.getBottom(),false));g.fillRoundedRectangle(r,radius);
 g.setColour(on?lavBright.withAlpha(.65f):line.withAlpha(.85f));g.drawRoundedRectangle(r,radius,1);
}
void LilaLook::drawComboBox(Graphics&g,int w,int h,bool,int,int,int,int,ComboBox&){
 auto r=Rectangle<float>(0,0,(float)w,(float)h).reduced(.75f);
 g.setGradientFill(ColourGradient(Colour(0xff302637),0,0,Colour(0xff211a26),0,(float)h,false));g.fillRoundedRectangle(r,7);
 g.setColour(line);g.drawRoundedRectangle(r,7,1);
 Path arrow;arrow.startNewSubPath(w-19.f,h*.43f);arrow.lineTo(w-14.f,h*.57f);arrow.lineTo(w-9.f,h*.43f);g.setColour(lavBright);g.strokePath(arrow,PathStrokeType(1.5f));
}
void LilaEditor::setup(Control& c,const char* id,const char* name,const String& suffix,bool rotary){
 c.slider.setSliderStyle(rotary?Slider::RotaryHorizontalVerticalDrag:Slider::LinearHorizontal);
 c.slider.setTextBoxStyle(rotary?Slider::TextBoxBelow:Slider::TextBoxRight,false,rotary?86:49,rotary?24:20);
 c.slider.setTextValueSuffix(suffix);c.slider.setRotaryParameters(pi*1.25f,pi*2.75f,true);
 c.slider.setTooltip(name);c.label.setText(name,dontSendNotification);c.label.setJustificationType(Justification::centred);
 c.label.setColour(Label::textColourId,rotary?ink:muted);
 c.label.setFont(Font(FontOptions(rotary?14.f:12.f,Font::bold)));
 addAndMakeVisible(c.slider);addAndMakeVisible(c.label);
 c.attach=std::make_unique<SA>(proc.state,id,c.slider);
 auto* p=proc.state.getParameter(id);
 c.slider.setDoubleClickReturnValue(true,p->convertFrom0to1(p->getDefaultValue()));
}
LilaEditor::LilaEditor(LilaProcessor& p):AudioProcessorEditor(&p),proc(p){
 setLookAndFeel(&look);
 setup(knobs[0],"drive","D R I V E"," dB",true);setup(knobs[1],"shape","S H A P E","%",true);setup(knobs[2],"ceiling","C E I L I N G"," dB",true);
 const char* ids[]={"punch","body","comp","width","clarity"};const char* names[]={"PUNCH","BODY","COMP","WIDTH","CLARITY"};
 for(int i=0;i<5;i++)setup(enhancements[(size_t)i],ids[i],names[i],"%",false);
 setup(mix,"mix","MIX","%",false);
 const char* xi[]={"output","bassFreq","low","high","smoothFreq","attack","release"};
 const char* xn[]={"OUTPUT","BASS FOCUS","LOW X-OVER","HIGH X-OVER","CLARITY FREQ","COMP ATTACK","COMP RELEASE"};
 const char* xs[]={" dB"," Hz"," Hz"," Hz"," Hz"," ms"," ms"};
 for(int i=0;i<7;i++){setup(extras[(size_t)i],xi[i],xn[i],xs[i],false);extras[(size_t)i].slider.setVisible(false);extras[(size_t)i].label.setVisible(false);}
 const char* modeNames[]={"CLEAN","SOFT","HARD","RAGE"};
 for(int i=0;i<4;i++){auto& m=modes[(size_t)i];addAndMakeVisible(m);m.setButtonText(modeNames[i]);m.onClick=[this,i]{auto* param=proc.state.getParameter("mode");param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1((float)i));param->endChangeGesture();};}
 for(auto* bt:{&bypass,&a,&b,&delta,&advanced,&guard,&match,&prev,&next})addAndMakeVisible(*bt);
 bypass.setClickingTogglesState(true);delta.setClickingTogglesState(true);guard.setClickingTogglesState(true);match.setClickingTogglesState(true);
 bypassAttach=std::make_unique<BA>(proc.state,"bypass",bypass);deltaAttach=std::make_unique<BA>(proc.state,"delta",delta);
 guardAttach=std::make_unique<BA>(proc.state,"guard",guard);matchAttach=std::make_unique<BA>(proc.state,"match",match);
 guard.setTooltip("Linked sample-peak guard with 0.8 dB margin; not a true-peak guarantee");
 match.setTooltip("Approximate RMS level match");
 guard.setVisible(false);match.setVisible(false);
 addAndMakeVisible(presets);addAndMakeVisible(quality);
 presets.setJustificationType(Justification::centred);
 for(int i=0;i<(int)LilaProcessor::presets.size();i++)presets.addItem(LilaProcessor::presets[(size_t)i].name,i+1);
 presets.setTextWhenNothingSelected("Current settings");presets.onChange=[this]{if(presets.getSelectedId()>0)proc.applyPreset(presets.getSelectedId()-1);};
 prev.onClick=[this]{presets.setSelectedId(std::max(1,presets.getSelectedId()-1));};
 next.onClick=[this]{presets.setSelectedId(std::min((int)LilaProcessor::presets.size(),presets.getSelectedId()+1));};
 quality.addItemList({"1x","2x","4x HQ","8x","16x"},1);qualityAttach=std::make_unique<CA>(proc.state,"quality",quality);
 ab[0]=proc.state.copyState();ab[1]=ab[0].createCopy();a.setToggleState(true,dontSendNotification);
 a.onClick=[this]{selectAB(0);};b.onClick=[this]{selectAB(1);};advanced.onClick=[this]{toggleAdvanced();};
 grain=Image(Image::ARGB,180,120,true);Random random(4419);
 for(int y=0;y<grain.getHeight();y++)for(int x=0;x<grain.getWidth();x++){
  float v=random.nextFloat();grain.setPixelAt(x,y,(v>.5f?Colours::white:Colours::black).withAlpha(.014f+.025f*std::abs(v-.5f)));}
 setResizable(true,true);setResizeLimits(780,500,1500,1000);setSize(960,600);startTimerHz(30);
}
LilaEditor::~LilaEditor(){stopTimer();setLookAndFeel(nullptr);}
void LilaEditor::selectAB(int index){
 if(activeAB==index)return;ab[activeAB]=proc.state.copyState();proc.state.replaceState(ab[index].createCopy());activeAB=index;
 a.setToggleState(index==0,dontSendNotification);b.setToggleState(index==1,dontSendNotification);presets.setSelectedId(0,dontSendNotification);
}
void LilaEditor::toggleAdvanced(){
 expanded=!expanded;advanced.setToggleState(expanded,dontSendNotification);
 for(auto& c:extras){c.slider.setVisible(expanded);c.label.setVisible(expanded);}
 guard.setVisible(expanded);match.setVisible(expanded);setSize(getWidth(),getHeight()+(expanded?145:-145));resized();repaint();
}
void LilaEditor::resized(){
 int w=getWidth(),h=getHeight();int extra=expanded?145:0,mainH=h-extra;
 int margin=14,headerH=45,scopeH=(int)(mainH*.285f),footerH=45,enhH=70;
 scopeArea={margin,headerH+7,w-2*margin,scopeH};
 int modeY=scopeArea.getBottom()+12,modeW=std::min(w-100,480);
 for(int i=0;i<4;i++)modes[(size_t)i].setBounds((w-modeW)/2+i*modeW/4,modeY,modeW/4-2,30);
 footerArea={margin,mainH-footerH-8,w-2*margin,footerH};
 enhanceArea={margin,footerArea.getY()-enhH-8,w-2*margin,enhH};
 knobArea={margin+28,modeY+36,w-2*(margin+28),std::max(90,enhanceArea.getY()-modeY-40)};
 for(int i=0;i<3;i++){auto r=knobArea.withTrimmedLeft(i*knobArea.getWidth()/3).withWidth(knobArea.getWidth()/3).reduced(14,3);
  knobs[(size_t)i].label.setBounds(r.removeFromTop(23));knobs[(size_t)i].slider.setBounds(r);}
 for(int i=0;i<5;i++){auto t=enhanceArea.withTrimmedLeft(i*enhanceArea.getWidth()/5).withWidth(enhanceArea.getWidth()/5).reduced(10,7);
  enhancements[(size_t)i].label.setBounds(t.removeFromTop(21));enhancements[(size_t)i].slider.setBounds(t);}
 bypass.setBounds(132,9,72,30);a.setBounds(218,9,39,30);b.setBounds(259,9,39,30);
 int px=345,pw=std::min(320,w-px-205);prev.setBounds(px-35,9,30,30);presets.setBounds(px,9,pw,30);next.setBounds(px+pw+5,9,30,30);
 auto f=footerArea.reduced(9,7);quality.setBounds(f.removeFromLeft(91));f.removeFromLeft(10);delta.setBounds(f.removeFromLeft(82));f.removeFromLeft(15);advanced.setBounds(f.removeFromRight(125));
 f.removeFromRight(15);mix.label.setBounds(f.removeFromLeft(46));mix.slider.setBounds(f);
 if(expanded){extraArea={margin,mainH,w-2*margin,extra-10};auto row=extraArea.reduced(10,8);
  auto r1=row.removeFromTop(56);for(int i=0;i<4;i++){auto c=r1.removeFromLeft((extraArea.getWidth()-20)/4).reduced(5,1);extras[(size_t)i].label.setBounds(c.removeFromTop(22));extras[(size_t)i].slider.setBounds(c);}
  auto r2=row.removeFromTop(56);for(int i=4;i<7;i++){auto c=r2.removeFromLeft((extraArea.getWidth()-20)/4).reduced(5,1);extras[(size_t)i].label.setBounds(c.removeFromTop(22));extras[(size_t)i].slider.setBounds(c);}
  guard.setBounds(r2.removeFromTop(25).reduced(2));match.setBounds(r2.removeFromTop(25).reduced(2));
 }
}
void LilaEditor::panel(Graphics&g,Rectangle<float> r,float radius){
 g.setColour(Colours::black.withAlpha(.21f));g.fillRoundedRectangle(r.translated(0,2),radius);
 g.setGradientFill(ColourGradient(Colour(0xff2b2231),r.getTopLeft(),Colour(0xff211a27),r.getBottomRight(),false));g.fillRoundedRectangle(r,radius);
 g.setColour(line.withAlpha(.8f));g.drawRoundedRectangle(r,radius,1);
}
void LilaEditor::paint(Graphics&g){
 auto r=getLocalBounds().toFloat();
 g.setGradientFill(ColourGradient(Colour(0xff33283e),r.getTopLeft(),Colour(0xff17121c),r.getBottomRight(),false));g.fillAll();
 // Broad muted contours bring texture and depth without hardware chrome or sci-fi lighting.
 Path p;p.startNewSubPath(0,r.getHeight()*.29f);p.cubicTo(r.getWidth()*.20f,r.getHeight()*.1f,r.getWidth()*.12f,r.getHeight()*.64f,r.getWidth()*.52f,r.getHeight()*.68f);
 p.cubicTo(r.getWidth()*.72f,r.getHeight()*.7f,r.getWidth()*.82f,r.getHeight()*.5f,r.getWidth(),r.getHeight()*.45f);p.lineTo(r.getWidth(),r.getHeight());p.lineTo(0,r.getHeight());p.closeSubPath();
 g.setGradientFill(ColourGradient(Colour(0xff46334e).withAlpha(.7f),0,r.getHeight(),Colour(0xff241b2c).withAlpha(.2f),r.getWidth(),0,false));g.fillPath(p);
 for(int i=0;i<6;i++){Path c;c.startNewSubPath(r.getWidth()*.81f+i*9,-10);c.cubicTo(r.getWidth()*.88f+i*10,39,r.getWidth()*.92f+i*11,16,r.getWidth()+10,73+i*9);g.setColour(lavender.withAlpha(.075f));g.strokePath(c,PathStrokeType(.7f));}
 if(grain.isValid()){g.setTiledImageFill(grain,0,0,.65f);g.fillRect(getLocalBounds());}
 g.setColour(lavender);g.setFont(Font(FontOptions(35.f,Font::bold)));g.drawText("lila.",18,0,105,45,Justification::centredLeft);
 g.setColour(muted);g.setFont(Font(FontOptions(11.f,Font::bold)));g.drawText("MASTER CLIPPER",getWidth()-163,9,145,30,Justification::centredRight);
 panel(g,knobArea.toFloat(),19);panel(g,enhanceArea.toFloat(),12);panel(g,footerArea.toFloat(),10);
 for(int i=1;i<5;i++){g.setColour(line.withAlpha(.5f));float x=(float)(enhanceArea.getX()+i*enhanceArea.getWidth()/5);g.drawVerticalLine((int)x,(float)enhanceArea.getY()+12,(float)enhanceArea.getBottom()-12);}
 if(expanded)panel(g,extraArea.toFloat(),12);
 drawScope(g);
}
void LilaEditor::drawScope(Graphics&g){
 auto r=scopeArea.toFloat();g.setColour(Colour(0xff130f18));g.fillRoundedRectangle(r,13);
 g.setColour(line);g.drawRoundedRectangle(r,13,1.1f);
 auto meters=r.removeFromRight(178).reduced(10,9);auto chart=r.reduced(12,10);chart.removeFromLeft(35);chart.removeFromBottom(16);
 float center=chart.getCentreY(),half=chart.getHeight()*.5f;
 auto mag=[&](float v){return jlimit(0.f,1.f,(lila::ampDb(v)+48.f)/48.f);};
 g.setFont(Font(FontOptions(10.f)));
 for(float d:{0.f,-12.f,-24.f,-36.f}){
  float yy=center-half*(d+48)/48;g.setColour(Colour(0xff33293a));g.drawHorizontalLine((int)yy,chart.getX(),chart.getRight());g.drawHorizontalLine((int)(2*center-yy),chart.getX(),chart.getRight());
  g.setColour(muted);g.drawText(String((int)d),Rectangle<float>(chart.getX()-34,yy-6,29,12),Justification::centredRight);
 }
 for(int i=1;i<8;i++){g.setColour(Colour(0xff2b2231));g.drawVerticalLine((int)(chart.getX()+chart.getWidth()*i/8.f),chart.getY(),chart.getBottom());}
 auto draw=[&](const auto& data,Colour c){
  Path wave;int n=(int)data.size();for(int i=0;i<n;i++){float x=chart.getX()+chart.getWidth()*i/(n-1.f),y=center-mag(data[(size_t)i])*half;if(i==0)wave.startNewSubPath(x,y);else wave.lineTo(x,y);}
  for(int i=n-1;i>=0;i--){float x=chart.getX()+chart.getWidth()*i/(n-1.f),y=center+mag(data[(size_t)i])*half;wave.lineTo(x,y);}wave.closeSubPath();
  g.setColour(c.withAlpha(.31f));g.fillPath(wave);g.setColour(c.withAlpha(.85f));g.strokePath(wave,PathStrokeType(.85f));
 };
 draw(scopeIn,Colour(0xff7e6093));draw(scopeOut,lavender);
 float c=proc.state.getRawParameterValue("ceiling")->load(),cy=center-half*mag(lila::db(c));float dash[]={4,3};g.setColour(lavBright.withAlpha(.65f));g.drawDashedLine({chart.getX(),cy,chart.getRight(),cy},dash,2,.9f);
 g.drawDashedLine({chart.getX(),2*center-cy,chart.getRight(),2*center-cy},dash,2,.9f);
 g.setColour(muted);g.drawText("IN",chart.getX(),chart.getBottom()+2,35,13,Justification::centredLeft);g.setColour(lavBright);g.drawText("OUT",chart.getX()+34,chart.getBottom()+2,40,13,Justification::centredLeft);
 g.setColour(muted);g.drawText("PEAK HISTORY",chart.getRight()-105,chart.getBottom()+2,105,13,Justification::centredRight);
 g.setColour(line.withAlpha(.6f));g.drawVerticalLine((int)meters.getX(),meters.getY(),meters.getBottom());
 meters.removeFromLeft(7);auto bars=meters.removeFromLeft(80);auto txt=meters.reduced(3,1);
 g.setColour(muted);g.drawText("IN          OUT",bars.removeFromTop(16),Justification::centred);
 float vals[]={inL,inR,outL,outR};for(int i=0;i<4;i++){
  float xx=bars.getX()+i*15.f+(i>=2?8.f:0.f);auto br=Rectangle<float>(xx,bars.getY()+4,10,bars.getHeight()-15);
  g.setColour(Colour(0xff2b2233));g.fillRoundedRectangle(br,3);
  float filled=br.getHeight()*mag(vals[i]);auto fill=br.withTop(br.getBottom()-filled);
  g.setGradientFill(ColourGradient(Colour(0xffe2b4f9),fill.getTopLeft(),Colour(0xff76518d),fill.getBottomLeft(),false));g.fillRoundedRectangle(fill,2);
 }
 auto number=[&](String label,String value){g.setColour(muted);g.setFont(Font(FontOptions(10.f)));g.drawText(label,txt.removeFromTop(13),Justification::centred);g.setColour(lavBright);g.setFont(Font(FontOptions(18.f,Font::bold)));g.drawText(value,txt.removeFromTop(24),Justification::centred);};
 number("TP EST.",dbText(tp));number("LUFS EST.",lufs<-90?"-inf":String(lufs,1));
 if(txt.getHeight()>15){g.setColour(muted);g.setFont(Font(FontOptions(10.f)));g.drawText("CORR "+String(corr,2),txt.removeFromTop(16),Justification::centred);} if(txt.getHeight()>13){g.setColour(muted);g.drawText("Δ "+dbText(clip),txt.removeFromTop(13),Justification::centred);}
}
void LilaEditor::timerCallback(){
 auto head=proc.scopeHead.load(std::memory_order_acquire);
 for(size_t i=0;i<scopeIn.size();i++){auto j=(head+i)%scopeIn.size();scopeIn[i]=proc.scope[j].in.load(std::memory_order_relaxed);scopeOut[i]=proc.scope[j].out.load(std::memory_order_relaxed);}
 auto peak=[](float& old,std::atomic<float>& v){old=std::max(old*.88f,v.exchange(0.f));};
 peak(inL,proc.readouts.inL);peak(inR,proc.readouts.inR);peak(outL,proc.readouts.outL);peak(outR,proc.readouts.outR);peak(tp,proc.readouts.truePeak);
 lufs=proc.readouts.lufs.load();corr=proc.readouts.corr.load();clip=proc.readouts.clip.load();
 int m=(int)proc.state.getRawParameterValue("mode")->load();for(int i=0;i<4;i++)modes[(size_t)i].setToggleState(i==m,dontSendNotification);
 knobs[1].slider.setEnabled(m!=2);
 repaint(scopeArea.expanded(1));
}
