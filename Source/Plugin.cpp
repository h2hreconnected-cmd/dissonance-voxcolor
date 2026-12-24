#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include "Core/PlaybackEngine.h"
#ifndef JUCE_WINDOWS
#define JUCE_WINDOWS 0
#endif
#include "Family.h"
#include "AboutCat.h"
namespace vox {
using namespace juce;
class Processor final:public AudioProcessor {
public:
    Family family;
    PlaybackEngine engine;
    Processor():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
                                              .withOutput("Out",AudioChannelSet::stereo(),true)) {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet();
        return in==l.getMainOutputChannelSet() && (in==AudioChannelSet::mono() || in==AudioChannelSet::stereo());
    }
    const String getName() const override { return "DISSONANCE VOXPAINT"; }
    void prepareToPlay(double rate,int) override { if(rate>0)engine.host=rate; }
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer&) override {
        if(family.activated&&buffer.getNumChannels())engine.process(buffer,getPlayHead());
    }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int,const String&) override {}
    void getStateInformation(MemoryBlock& b) override {
        MemoryOutputStream stream(b,false);engine.snapshot().write(stream);
    }
    void setStateInformation(const void* d,int n) override {
        if(!d||n<=0)return;
        MemoryInputStream stream(d,size_t(n),false);
        if(auto p=Project::read(stream)){engine.stop();engine.submit(*p);}
    }
};
}
#include "UI/Editor.h"
juce::AudioProcessorEditor* vox::Processor::createEditor(){return new vox::Editor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new vox::Processor;}
