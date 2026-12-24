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
inline const Param params[3][6]={
    {{"DRY / WET"," %",0,100,50,1},{"SIZE"," %",0,100,70,1},{"DECAY"," s",.1,10,1.5,.01},
     {"PRE-DELAY"," ms",0,250,0,1},{"HPF"," Hz",20,2000,150,1},{"LPF"," Hz",1000,20000,8000,1}},
    {{"PITCH"," st",-24,0,-12,.1},{"FORMANT"," st",-12,12,-4,.1},{"DRIVE"," %",0,100,15,1},
     {"DEPTH"," %",0,100,30,1},{"MIX"," %",0,100,100,1},{"DARK","",0,1,0,1}},
    {{"MIX"," %",0,100,50,1},{"RATE","",4,32,16,4},{"REPEATS","",1,32,4,1},{"DECAY"," %",0,100,0,1},{"GATE"," %",1,100,100,1},{"SMOOTH"," ms",0,50,5,1}}
};
struct Paint {
    int a,b,fx;
    float bpm=120; bool reverse=false;
    std::array<float,6> v{};
    Paint(int start,int end,int kind):a(start),b(end),fx(kind){
        for(int i=0;i<6;i++)v[i]=float(params[fx][i].def);
    }
};
struct Project {
    int rate=48000, bits=32;
    bool norm=false;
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
        out.writeInt(0x56505833);out.writeInt(rate);out.writeInt(bits);out.writeBool(norm);
        out.writeInt(int(clips.size()));
        for(auto& c:clips){
            out.writeInt(c.at);out.writeInt(c.length);
            for(int ch=0;ch<2;ch++)out.write(c.data->getReadPointer(ch,c.offset),size_t(c.length)*4);
        }
        out.writeInt(int(regions.size()));
        for(auto& r:regions){
            out.writeInt(r.a);out.writeInt(r.b);out.writeInt(r.fx);
            for(float f:r.v)out.writeFloat(f);
            out.writeFloat(r.bpm);out.writeBool(r.reverse);
        }
        out.writeInt(0x454e4421);
    }
    static std::optional<Project> read(InputStream& in){
        Project p;
        int magic=in.readInt();if(magic!=0x56505832&&magic!=0x56505833)return {};
        p.rate=in.readInt();p.bits=in.readInt();p.norm=in.readBool();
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
            if(a<0||a>=b||b>p.size()||(fx<0||fx>(magic==0x56505833?2:1)))return {};
            Paint r(a,b,fx);
            for(int i=0;i<6;i++){
                auto& spec=params[fx][i];float f=in.readFloat();
                if(!(f>=float(spec.lo)&&f<=float(spec.hi)))return {};
                r.v[i]=f;
            }
            if(magic==0x56505833){r.bpm=in.readFloat();r.reverse=in.readBool();if(!(r.bpm>=20&&r.bpm<=400))return {};}
            p.regions.push_back(r);
        }
        if(in.readInt()!=0x454e4421)return {};
        return p;
    }
};
}
