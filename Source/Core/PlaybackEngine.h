#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
namespace vox {
class PlaybackEngine {
    juce::CriticalSection lock;
    juce::AudioBuffer<float> audio;
    double sourceRate=44100, hostRate=44100, cursor=0;
    bool playing=false;
    std::atomic<int> visible{0};
    std::atomic<bool> active{false};
public:
    void prepare(double rate) { const juce::ScopedLock guard(lock); hostRate=rate>0?rate:44100; }
    void load(juce::AudioBuffer<float>&& data,double rate) {
        const juce::ScopedLock guard(lock);
        audio=std::move(data); sourceRate=rate; cursor=0; playing=false; active=false; visible=0;
    }
    void play() { const juce::ScopedLock guard(lock); if(audio.getNumSamples()==0)return; if(cursor>=audio.getNumSamples())cursor=0; playing=true; active=true; }
    void pause() { const juce::ScopedLock guard(lock); playing=false; active=false; }
    void stop() { const juce::ScopedLock guard(lock); playing=false; active=false; cursor=0; visible=0; }
    bool isPlaying() const { return active.load(); }
    int position() const { return visible.load(); }
    void process(juce::AudioBuffer<float>& out) {
        const juce::ScopedTryLock guard(lock);
        if(!guard.isLocked() || !playing) return;
        out.clear();
        const int n=audio.getNumSamples();
        for(int i=0;i<out.getNumSamples();++i) {
            if(cursor>=n){playing=false;active=false;break;}
            int a=int(cursor), b=juce::jmin(a+1,n-1);
            float f=float(cursor-a);
            for(int c=0;c<out.getNumChannels();++c) {
                int ch=juce::jmin(c,audio.getNumChannels()-1);
                float x=audio.getSample(ch,a), y=audio.getSample(ch,b);
                out.setSample(c,i,x+(y-x)*f);
            }
            cursor+=sourceRate/hostRate;
        }
        visible=int(juce::jmin(cursor,double(n)));
    }
};
}
