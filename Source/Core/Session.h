#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <optional>
namespace vox {
using namespace juce;
using Buffer=AudioBuffer<float>;
constexpr int limit=12000000;
struct Clip {
    std::shared_ptr<Buffer> data;
    int at, offset, length;
    int end() const { return at+length; }
};
struct Param { const char *name,*unit; double lo,hi,def,step; };
inline const Param params[12][7]={
    {{"MIX"," %",0,100,50,1},{"SIZE"," %",0,100,70,1},{"DECAY"," s",.1,10,1.5,.01},
     {"PRE-DELAY"," ms",0,250,0,1},{"HPF"," Hz",20,2000,150,1},{"LPF"," Hz",1000,20000,8000,1}},
    {{"PITCH"," st",-24,0,-12,.1},{"FORMANT"," st",-12,12,-4,.1},{"DRIVE"," %",0,100,15,1},
     {"DEPTH"," %",0,100,30,1},{"MIX"," %",0,100,100,1},{"DARK","",0,1,0,1}},
    {{"MIX"," %",0,100,50,1},{"RATE","",4,32,16,4},{"REPEATS","",1,32,4,1},{"DECAY"," %",0,100,0,1},{"GATE"," %",1,100,100,1},{"SMOOTH"," ms",0,50,5,1}},
    {{"MIX"," %",0,100,35,1},{"TIME","",0,3,0,1},{"FEEDBACK"," %",0,85,40,1},{"WIDTH"," %",0,100,100,1},{"HPF"," Hz",20,2000,200,1},{"LPF"," Hz",1000,20000,6000,1},{"DUCKING"," %",0,100,30,1}},
    {{"MIX"," %",0,100,50,1},{"PITCH"," st",0,24,12,.1},{"FORMANT"," st",-12,12,0,.1},{"DETUNE"," cents",0,50,0,1},{"WIDTH"," %",0,100,100,1},{"TONE"," %",0,100,50,1}},
    {{"MIX"," %",0,100,65,1},{"DRIVE"," %",0,100,30,1},{"WOW"," %",0,100,15,1},{"FLUTTER"," %",0,100,10,1},{"TONE"," %",0,100,65,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"DELAY"," ms",8,80,23,1},{"DETUNE"," %",0,100,22,1},{"WIDTH"," %",0,100,80,1},{"PAN"," %",-100,100,0,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"HPF"," Hz",50,1500,350,1},{"LPF"," Hz",1600,9000,3400,1},{"BITS"," ",3,16,8,1},{"DRIVE"," %",0,100,18,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"PITCH"," st",0,24,12,1},{"CURVE"," ",0.2,4,1.5,.05},{"SPEED"," x",0.25,4,1,.05},{"FILTER"," Hz",500,18000,8500,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"GRAIN"," ms",10,250,90,1},{"POSITION"," %",0,100,35,1},{"RANDOM"," %",0,100,30,1},{"PITCH"," st",-24,24,0,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"GRAIN"," ms",10,250,75,1},{"STRETCH"," x",0.25,4,2,.05},{"RANDOM"," %",0,100,15,1},{"PITCH"," st",-24,24,0,1},{"GAIN"," dB",-24,6,0,1}},
    {{"MIX"," %",0,100,65,1},{"SPEED"," x",0.25,3,1,.05},{"PITCH"," st",-24,24,0,1},{"FADE"," ms",0,250,15,1},{"TONE"," Hz",500,20000,16000,1},{"GAIN"," dB",-24,6,0,1}}
};
struct Paint {
    int a,b,fx;
    float bpm=120; bool reverse=false; int mode=1; int channel=0; bool bypass=false; float fadeMs=5,amount=100;
    std::array<float,7> v{};
    Paint(int start,int end,int kind):a(start),b(end),fx(kind){
        if(fx==0||fx==4)mode=0;
        for(int i=0;i<(fx==3?7:6);i++)v[i]=float(params[fx][i].def);
    }
};
struct Project {
    int rate=48000, bits=32;
    bool norm=false;
    float inputDb=0,masterMix=100,outputDb=0;
    std::vector<Clip> clips;
    std::vector<Paint> regions;
    int size() const {int n=0; for(auto& c:clips)n=jmax(n,c.end());return n;}
    bool fits(int a,int n,int skip=-1) const {
        if(a<0||n<=0||n>limit-a)return false;
        for(int i=0;i<int(clips.size());i++)
            if(i!=skip && a<clips[i].end() && a+n>clips[i].at)return false;
        return true;
    }
    void write(OutputStream& out) const {
        out.writeInt(0x5650583a);out.writeInt(rate);out.writeInt(bits);out.writeBool(norm);out.writeFloat(inputDb);out.writeFloat(masterMix);out.writeFloat(outputDb);
        out.writeInt(int(clips.size()));
        for(auto& c:clips){
            out.writeInt(c.at);out.writeInt(c.length);
            for(int ch=0;ch<2;ch++)out.write(c.data->getReadPointer(ch,c.offset),size_t(c.length)*4);
        }
        out.writeInt(int(regions.size()));
        for(auto& r:regions){
            out.writeInt(r.a);out.writeInt(r.b);out.writeInt(r.fx);
            for(int i=0;i<7;i++)out.writeFloat(r.v[i]);
            out.writeFloat(r.bpm);out.writeBool(r.reverse);out.writeInt(r.mode);out.writeBool(r.bypass);out.writeFloat(r.fadeMs);out.writeInt(r.channel);out.writeFloat(r.amount);
        }
        out.writeInt(0x454e4421);
    }
    static std::optional<Project> read(InputStream& in){
        Project p;
        int magic=in.readInt();if(magic!=0x56505832&&magic!=0x56505833&&magic!=0x56505834&&magic!=0x56505835&&magic!=0x56505836&&magic!=0x56505837&&magic!=0x56505838&&magic!=0x56505839&&magic!=0x5650583a)return {};
        p.rate=in.readInt();p.bits=in.readInt();p.norm=in.readBool();
        if(magic>=0x56505836){p.inputDb=in.readFloat();p.masterMix=in.readFloat();p.outputDb=in.readFloat();if(!(p.inputDb>=-24&&p.inputDb<=12&&p.outputDb>=-24&&p.outputDb<=12&&p.masterMix>=0&&p.masterMix<=100))return {};}
        if(p.rate<8000||p.rate>192000||(p.bits!=24&&p.bits!=32))return {};
        int count=in.readInt();
        if(count<0||count>256)return {};
        while(count-->0){
            int a=in.readInt(),n=in.readInt();
            if(!p.fits(a,n)||in.getNumBytesRemaining()<8LL*n)return {};
            auto d=std::make_shared<Buffer>(2,n);
            for(int ch=0;ch<2;ch++)
                if(in.read(d->getWritePointer(ch),4*n)!=4*n)return {};
            p.clips.push_back({d,a,0,n});
        }
        count=in.readInt();
        if(count<0||count>256)return {};
        while(count-->0){
            int a=in.readInt(),b=in.readInt(),fx=in.readInt();
            if(a<0||a>=b||b>p.size()||(fx<0||fx>(magic>=0x5650583a?11:magic>=0x56505835?4:magic==0x56505834?3:magic==0x56505833?2:1)))return {};
            Paint r(a,b,fx);
            for(int i=0;i<(fx==3?7:6);i++){
                auto& spec=params[fx][i];float f=in.readFloat();
                if(!(f>=float(spec.lo)&&f<=float(spec.hi)))return {};
                r.v[i]=f;
            }
            if((magic>=0x56505834)&&fx!=3)in.readFloat();
            if(magic!=0x56505832){r.bpm=in.readFloat();r.reverse=in.readBool();if(!(r.bpm>=20&&r.bpm<=400))return {};}
            
            if(magic>=0x56505834){r.mode=in.readInt();if(r.mode<0||r.mode>(fx==4?1:2))return {};}
            if(magic>=0x56505837){r.bypass=in.readBool();r.fadeMs=in.readFloat();if(!(r.fadeMs>=0&&r.fadeMs<=100))return {};}
            if(fx==0&&magic<0x56505838)r.mode=0;
            if(magic>=0x56505839){r.channel=in.readInt();if(r.channel<0||r.channel>2)return {};}
            if(magic>=0x5650583a){r.amount=in.readFloat();if(!(r.amount>=0&&r.amount<=100))return {};}
            p.regions.push_back(r);
        }
        if(in.readInt()!=0x454e4421)return {};
        return p;
    }
};
}
