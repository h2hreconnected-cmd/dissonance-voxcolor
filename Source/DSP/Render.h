#pragma once
#include "../Core/Session.h"
#include <signalsmith-stretch/signalsmith-stretch.h>
namespace vox {
inline float edge(int i,int n,int rate){
    return jmin(1.f,float(jmin(i,n-1-i))/jmax(1,jmin(n/3,rate/200)));
}
inline void demon(Buffer& out,const Paint& r,int rate,int lead){
    int n=r.b-r.a, pad=rate/5, total=n+2*pad;
    Buffer input(2,total), shifted(2,total);
    input.clear();
    int pos=lead+r.a;
    int low=jmax(0,pos-pad),high=jmin(out.getNumSamples(),pos+n+pad);
    for(int c=0;c<2;c++) input.copyFrom(c,low-pos+pad,out,c,low,high-low);
    auto& v=r.v;
    signalsmith::stretch::SignalsmithStretch<float> pitch(42);
    pitch.presetDefault(2,float(rate));
    pitch.setTransposeSemitones(v[0]);
    pitch.setFormantSemitones(v[1],true);
    if(!pitch.exact(input.getArrayOfReadPointers(),total,shifted.getArrayOfWritePointers(),total))return;
    for(int c=0;c<2;c++){
        float bass=0;
        for(int i=0;i<n;i++){
            float& x=out.getWritePointer(c)[pos+i];
            float y=shifted.getSample(c,pad+i);
            bass+=(y-bass)*(1.f-std::exp(-1300.f/rate));
            y+=bass*v[3]*.012f;
            float gain=1+v[2]*(v[5]?.11f:.035f);
            if(v[5])y=.68f*std::tanh(2*y*gain);
            else if(v[2]>0)y=std::tanh(y*gain)/std::sqrt(gain);
            x+=(y-x)*v[4]*.01f*edge(i,n,rate);
        }
    }
}
inline void stuffer(Buffer& out,const Paint& r,int rate,int lead){
    int n=r.b-r.a,pos=lead+r.a;
    if(n<=0)return;
    int division=r.v[1]<6?4:r.v[1]<12?8:r.v[1]<24?16:32;
    int slice=jlimit(1,n,roundToInt(rate*60.0/jlimit(20.f,400.f,r.bpm)*4/division));
    int repeats=jlimit(1,32,int(r.v[2]));
    int gate=jlimit(1,slice,roundToInt(slice*r.v[4]*.01f));
    int fade=jmin(gate/2,roundToInt(rate*r.v[5]*.001f));
    Buffer source(2,n);for(int c=0;c<2;c++)source.copyFrom(c,0,out,c,pos,n);
    for(int c=0;c<2;c++)for(int i=0;i<n;i++){
        int step=i/slice,k=i%slice,base=(step/repeats)*repeats*slice;
        int len=jmin(slice,n-base),idx=jmin(k,len-1);
        if(r.reverse)idx=len-1-idx;
        float env=k<gate?1.f:0.f;
        if(fade>0&&k<gate)env=jlimit(0.f,1.f,float(jmin(k,gate-1-k))/fade);
        float y=source.getSample(c,base+idx)*env*std::pow(1.f-r.v[3]*.01f,float(step%repeats));
        float x=source.getSample(c,i);
        out.setSample(c,pos+i,x+(y-x)*r.v[0]*.01f*edge(i,n,rate));
    }
}
inline int tail(const Paint& r,int rate){
    return r.fx?0:int((r.v[2]+.001f*r.v[3])*rate);
}
inline void backverb(Buffer& out,const Paint& r,int rate,int lead){
    auto& v=r.v;
    int n=r.b-r.a, delay=int(rate*.001f*v[3]), end=lead+r.b;
    int len=n+tail(r,rate)-delay;
    Buffer rev(2,len);rev.clear();
    for(int c=0;c<2;c++)
        for(int i=0;i<n;i++) rev.setSample(c,i,out.getSample(c,end-1-i)*edge(i,n,rate));
    Reverb reverb;
    Reverb::Parameters p;
    p.roomSize=.01f*v[1];p.wetLevel=.45f;p.dryLevel=0;p.damping=.35f;
    reverb.setSampleRate(rate);reverb.setParameters(p);
    float silence[1024]={},right[1024]={};
    for(int i=0;i<rate/50+1024;i+=1024)reverb.processStereo(silence,right,1024);
    reverb.processStereo(rev.getWritePointer(0),rev.getWritePointer(1),len);
    for(int c=0;c<2;c++){
        float hp=0,lp=0,mix=.01f*v[0];
        float h=1-std::exp(-6.283185f*v[4]/rate),l=1-std::exp(-6.283185f*v[5]/rate);
        for(int i=0;i<n;i++)out.getWritePointer(c)[end-1-i]*=1-mix*edge(i,n,rate);
        for(int i=0;i<len;i++){
            float x=rev.getSample(c,i);
            hp+=h*(x-hp);lp+=l*(x-hp-lp);
            float env=1.f-float(jmax(0,i-n))/jmax(1,len-n);
            out.addSample(c,end-1-delay-i,lp*env*env*mix);
        }
    }
}
struct Render {
    Buffer dry,wet;
    int lead=0,rate=0;
    std::vector<float> peaks;
    explicit Render(const Project& p):rate(p.rate){
        for(auto& r:p.regions)lead=jmax(lead,tail(r,rate)-r.a);
        dry.setSize(2,p.size()+lead);dry.clear();
        for(auto& clip:p.clips)
            for(int c=0;c<2;c++)dry.copyFrom(c,lead+clip.at,*clip.data,c,clip.offset,clip.length);
        for(int c=0;c<2;c++)for(int i=0;i<dry.getNumSamples();i++){
            float& x=dry.getWritePointer(c)[i];
            if(!std::isfinite(x))x=0;
            x=jlimit(-32.f,32.f,x);
        }
        float peak=dry.getNumSamples()?dry.getMagnitude(0,dry.getNumSamples()):0;
        if(p.norm&&peak>1.e-9f)dry.applyGain(1/peak);
        wet.makeCopyOf(dry);
        for(auto& r:p.regions){
            if(r.fx==2)stuffer(wet,r,rate,lead);
            else if(r.fx==1)demon(wet,r,rate,lead);
            else backverb(wet,r,rate,lead);
        }
        peaks.resize(16384);
        for(int i=0;i<wet.getNumSamples();i++)for(int c=0;c<2;c++){
            auto& y=wet.getWritePointer(c)[i];
            if(!std::isfinite(y))y=0;
            auto& a=peaks[static_cast<size_t>(i)*peaks.size()/wet.getNumSamples()];
            a=jmax(a,std::abs(y));
        }
    }
};
}
