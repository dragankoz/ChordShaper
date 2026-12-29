#include <juce_audio_utils/juce_audio_utils.h>
using namespace juce;
struct W : DocumentWindow { W():DocumentWindow("host",Colours::black,7){setUsingNativeTitleBar(true);} void closeButtonPressed()override{} };
struct Target : Component, FileDragAndDropTarget { String& log; int moves=0; Target(String& l):log(l){setSize(300,200);} void paint(Graphics& g)override{g.fillAll(Colours::darkred);}
 bool isInterestedInFileDrag(const StringArray&f)override{ if(!moves++) log<<" [interest "<<f.joinIntoString("|")<<"]"; return true;}
 void filesDropped(const StringArray&f,int,int)override{ log<<" [DROPPED "<<f.joinIntoString("|")<<" size "<<File(f[0]).getSize()<<"]"; FileInputStream in{File{f[0]}}; MidiFile m; log<<" midi ok "<<(int)m.readFrom(in)<<" events "<<(m.getNumTracks()?m.getTrack(0)->getNumEvents():-1);} };
struct App : JUCEApplication, Timer {
 const String getApplicationName()override{return "h";} const String getApplicationVersion()override{return "1";}
 VST3PluginFormat f; std::unique_ptr<AudioPluginInstance> p; std::unique_ptr<W> w,w2; int n=0; String log;
 void initialise(const String& a)override{
  OwnedArray<PluginDescription> d; f.findAllTypesForFile(d,a.unquoted()); log<<"types "<<d.size(); if(d.isEmpty()){done();return;}
  String e; p=f.createInstanceFromDescription(*d[0],44100,512,e); log<<" "<<d[0]->name<<" inst "<<(int)d[0]->isInstrument<<" midiOut "<<(int)p->producesMidi()<<" "<<e;
  p->prepareToPlay(44100,512); AudioBuffer<float> b(jmax(2,p->getTotalNumOutputChannels()),512); MidiBuffer m; m.addEvent(MidiMessage::noteOn(1,50,0.8f),3); p->processBlock(b,m);
  log<<" notes:"; for(auto x:m) if(x.getMessage().isNoteOn()) log<<" "<<x.getMessage().getNoteNumber(); for(int i=0;i<20;++i){m.clear();p->processBlock(b,m);} log<<" level "<<b.getMagnitude(0,512);
  w=std::make_unique<W>(); auto* ed=p->createEditorIfNeeded(); log<<" editor "<<(ed?ed->getBounds().toString():"none"); w->setContentOwned(ed,true); w->centreWithSize(w->getWidth(),w->getHeight()); w->setTopLeftPosition(10,30); w->setVisible(true); w2=std::make_unique<W>(); w2->setContentOwned(new Target(log),true); w2->setTopLeftPosition(1040,300); w2->setVisible(true); startTimer(25000);}
 void done(){File("C:\\t\\host.txt").replaceWithText(log); quit();}
 void timerCallback()override{ stopTimer(); w=nullptr; w2=nullptr; log<<" closed"; p=nullptr; done();}
 void shutdown()override{} };
START_JUCE_APPLICATION(App)
