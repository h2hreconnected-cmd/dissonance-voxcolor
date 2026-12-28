#pragma once
#include "../Core/Session.h"
#include <signalsmith-stretch/signalsmith-stretch.h>
namespace vox {
inline float edge(int i,int n,int rate,float ms=5){
    if(ms<=0)return 1.f;
    return jmin(1.f,float(jmin(i,n-1-i))/jmax(1,jmin(n/3,roundToInt(rate*ms*.001f))));
}
#include "Texture.h"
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
            x+=(y-x)*v[4]*.01f*edge(i,n,rate,r.fadeMs);
        }
    }
}
inline void octaveUp(Buffer& out,const Paint& r,int rate,int lead){
    const auto& v=r.v;if(v[0]<=0)return;
    int n=r.b-r.a,pad=rate/5,total=n+2*pad,pos=lead+r.a;
    Buffer input(2,total),shifted(2,total),other(2,total);input.clear();
    int low=jmax(0,pos-pad),high=jmin(out.getNumSamples(),pos+n+pad);
    for(int c=0;c<2;c++)input.copyFrom(c,low-pos+pad,out,c,low,high-low);
    auto shift=[&](Buffer& dest,float semitones){
        signalsmith::stretch::SignalsmithStretch<float> pitch(42);
        pitch.presetDefault(2,float(rate));pitch.setTransposeSemitones(semitones);
        pitch.setFormantSemitones(v[2],true);
        return pitch.exact(input.getArrayOfReadPointers(),total,dest.getArrayOfWritePointers(),total);
    };
    if(!shift(shifted,v[1]-v[3]*.01f))return;
    if(v[3]>0&&!shift(other,v[1]+v[3]*.01f))return;
    // Estimate a linked gain for both shifted channels. Keep the dry harmony at unity.
    double originalEnergy=0,shiftEnergy=0;
    for(int c=0;c<2;c++)for(int i=0;i<n;i++){
        float x=input.getSample(c,pad+i);
        float y=(c&&v[3]>0?other:shifted).getSample(c,pad+i);
        originalEnergy+=x*x;
        shiftEnergy+=y*y;
    }
    float match=shiftEnergy>1.e-9?jlimit(.5f,4.f,float(std::sqrt(originalEnergy/shiftEnergy))):1.f;
    float lp[2]={};float coeff=1-std::exp(-6.283185f*(1000.f+v[5]*170.f)/rate);
    for(int i=0;i<n;i++){
        float a=shifted.getSample(0,pad+i),b=v[3]>0?other.getSample(1,pad+i):shifted.getSample(1,pad+i);
        float mid=(a+b)*.5f, width=v[4]*.01f,wet[2]={mid+(a-mid)*width,mid+(b-mid)*width};
        float mix=v[0]*.01f*edge(i,n,rate,r.fadeMs);
        for(int c=0;c<2;c++){
            float x=out.getSample(c,pos+i);lp[c]+=coeff*(match*wet[c]-lp[c]);
            float y=r.mode==0?lp[c]:x+lp[c];
            out.setSample(c,pos+i,x+(y-x)*mix);
        }
    }
}
inline void stuffer(Buffer& out,const Paint& r,int rate,int lead){
    int n=r.b-r.a,pos=lead+r.a;
    if(n<=0)return;
    int division=r.v[1]<6?4:r.v[1]<12?8:r.v[1]<24?16:32;
    int slice=jlimit(1,n,roundToInt(rate*60.0/jlimit(20.f,400.f,r.bpm)*4/division));
    int repeats=jlimit(1,32,int(r.v[2]));
    // A region shorter than one beat division would otherwise replay itself once.
    if(repeats>1&&slice==n)slice=jmax(1,n/repeats);
    int gate=jlimit(1,slice,roundToInt(slice*r.v[4]*.01f));
    int fade=jmin(gate/4,roundToInt(rate*r.v[5]*.001f));
    Buffer source(2,n);for(int c=0;c<2;c++)source.copyFrom(c,0,out,c,pos,n);
    for(int c=0;c<2;c++)for(int i=0;i<n;i++){
        int step=i/slice,k=i%slice,base=(step/repeats)*repeats*slice;
        int len=jmin(slice,n-base),idx=jmin(k,len-1);
        if(r.reverse)idx=len-1-idx;
        float env=k<gate?1.f:0.f;
        if(fade>0&&k<gate)env=jlimit(0.f,1.f,float(jmin(k,gate-1-k))/fade);
        float y=source.getSample(c,base+idx)*env*std::pow(1.f-r.v[3]*.01f,float(step%repeats));
        float x=source.getSample(c,i);
        out.setSample(c,pos+i,x+(y-x)*r.v[0]*.01f*edge(i,n,rate,r.fadeMs));
    }
}
inline int echoDelay(const Paint& r,int rate){
    const float divisions[]={4,8,16,32};
    return jmax(1,roundToInt(rate*60.0/jlimit(20.f,400.f,r.bpm)*4/divisions[jlimit(0,3,int(r.v[1]))]));
}
inline int echoTail(const Paint& r,int rate){
    if(r.bypass||r.fx!=3||r.v[0]<=0)return 0;
    float fb=r.v[2]*.01f;
    int taps=fb<=0?1:jlimit(1,32,1+int(std::ceil(std::log(.001f)/std::log(fb))));
    return jmin(rate*12,echoDelay(r,rate)*taps);
}
inline void throwvox(Buffer& out,const Paint& r,int rate,int lead){
    int n=r.b-r.a,pos=lead+r.a,d=echoDelay(r,rate),tail=echoTail(r,rate);
    if(!tail||n<=0)return;
    Buffer src(2,n);for(int c=0;c<2;c++)src.copyFrom(c,0,out,c,pos,n);
    int len=jmin(n+tail,out.getNumSamples()-pos);
    Buffer delay(2,d);delay.clear();
    float hp[2]={},lp[2]={},env=0;
    float h=1-std::exp(-6.283185f*r.v[4]/rate),l=1-std::exp(-6.283185f*r.v[5]/rate);
    float mix=r.v[0]*.01f,fb=r.v[2]*.01f,width=r.v[3]*.01f;
    for(int i=0;i<len;i++){
        int k=i%d;float a=delay.getSample(0,k),b=delay.getSample(1,k);
        float x=i<n?src.getSample(0,i)*edge(i,n,rate,r.fadeMs):0;
        float y=i<n?src.getSample(1,i)*edge(i,n,rate,r.fadeMs):0;
        if(r.mode==0)x=y=(x+y)*.5f;
        if(r.mode==2){float m=(x+y)*.5f;x=m;y=0;}
        delay.setSample(0,k,x+fb*(r.mode==2?b:a));
        delay.setSample(1,k,y+fb*(r.mode==2?a:b));
        float mid=(a+b)*.5f;
        float wet[2]={mid+(a-mid)*width,mid+(b-mid)*width};
        float activity=jmax(std::abs(out.getSample(0,pos+i)),std::abs(out.getSample(1,pos+i)));
        env+=(activity-env)*(activity>env?.02f:.001f);
        float duck=1-r.v[6]*.01f*jlimit(0.f,1.f,env*4);
        float fade=jlimit(0.f,1.f,float(len-1-i)/jmax(1,rate/50));
        for(int c=0;c<2;c++){hp[c]+=h*(wet[c]-hp[c]);lp[c]+=l*(wet[c]-hp[c]-lp[c]);
            out.addSample(c,pos+i,lp[c]*mix*duck*fade);}
    }
}
inline int tail(const Paint& r,int rate){
    return (r.bypass||r.fx||r.mode==1||r.v[0]<=0)?0:int((r.v[2]+.001f*r.v[3])*rate);
}
inline int postTail(const Paint& r,int rate){
    if(r.fx==0&&!r.bypass&&r.mode!=0&&r.v[0]>0)return int((r.v[2]+.001f*r.v[3])*rate);
    return echoTail(r,rate);
}
inline void backverb(Buffer& out,const Paint& r,int rate,int lead){
    auto& v=r.v;if(v[0]<=0||r.mode==1)return;
    int n=r.b-r.a, delay=int(rate*.001f*v[3]), end=lead+r.b;
    int len=n+tail(r,rate)-delay;
    Buffer rev(2,len);rev.clear();
    for(int c=0;c<2;c++)
        for(int i=0;i<n;i++) rev.setSample(c,i,out.getSample(c,end-1-i)*edge(i,n,rate,r.fadeMs));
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
        for(int i=0;i<len;i++){
            float x=rev.getSample(c,i);
            hp+=h*(x-hp);lp+=l*(x-hp-lp);
            float env=1.f-float(jmax(0,i-n))/jmax(1,len-n);
            out.addSample(c,end-1-delay-i,lp*env*env*mix);
        }
    }
}
inline void backverbPost(Buffer& out,const Paint& r,int rate,int lead){
    if(r.fx!=0||r.mode==0||r.bypass||r.v[0]<=0)return;
    const auto& v=r.v;int n=r.b-r.a,pos=lead+r.a,delay=int(rate*.001f*v[3]);
    int len=n+postTail(r,rate)-delay;
    Buffer rev(2,len);rev.clear();
    for(int c=0;c<2;c++)for(int i=0;i<n;i++)rev.setSample(c,i,out.getSample(c,pos+i)*edge(i,n,rate,r.fadeMs));
    Reverb reverb;Reverb::Parameters p;p.roomSize=.01f*v[1];p.wetLevel=.45f;p.dryLevel=0;p.damping=.35f;
    reverb.setSampleRate(rate);reverb.setParameters(p);
    float silence[1024]={},right[1024]={};
    for(int i=0;i<rate/50+1024;i+=1024)reverb.processStereo(silence,right,1024);
    reverb.processStereo(rev.getWritePointer(0),rev.getWritePointer(1),len);
    for(int c=0;c<2;c++){
        float hp=0,lp=0,h=1-std::exp(-6.283185f*v[4]/rate),l=1-std::exp(-6.283185f*v[5]/rate);
        for(int i=0;i<len;i++){float x=rev.getSample(c,i);hp+=h*(x-hp);lp+=l*(x-hp-lp);
            float env=1.f-float(jmax(0,i-n))/jmax(1,len-n);
            out.addSample(c,pos+delay+i,lp*env*env*v[0]*.01f);}
    }
}
struct Render {
    Buffer dry,wet;
    int lead=0,rate=0,post=0,sourceLength=0;
    std::vector<float> peaks;
    std::array<std::vector<float>,2> stereoPeaks;
    std::array<std::vector<float>,2> rms;
    explicit Render(const Project& p,const Render* base=nullptr):rate(p.rate){
        if(p.masterMix>0)for(auto& r:p.regions)lead=jmax(lead,tail(r,rate)-r.a);
        sourceLength=p.size();if(p.masterMix>0)for(auto& r:p.regions)post=jmax(post,r.b+postTail(r,rate)-sourceLength);
        // A temporary appended stroke can reuse all prior effects before master processing.
        bool append=base&&!p.regions.empty()&&base->lead==lead&&base->post==post&&
                    p.masterMix==100&&p.outputDb==0&&sourceLength==base->sourceLength&&rate==base->rate;
        if(append){
            dry.makeCopyOf(base->dry);
            wet.makeCopyOf(base->wet);
        }else{
            dry.setSize(2,p.size()+lead+post);dry.clear();
            for(auto& clip:p.clips)
                for(int c=0;c<2;c++)dry.copyFrom(c,lead+clip.at,*clip.data,c,clip.offset,clip.length);
            for(int c=0;c<2;c++)for(int i=0;i<dry.getNumSamples();i++){
                float& x=dry.getWritePointer(c)[i];
                if(!std::isfinite(x))x=0;
            }
            float peak=dry.getNumSamples()?jmax(dry.getMagnitude(0,dry.getNumSamples()),dry.getMagnitude(1,dry.getNumSamples())):0;
            if(p.norm&&peak>1.e-9f)dry.applyGain(1/peak);
            if(p.inputDb!=0)dry.applyGain(Decibels::decibelsToGain(p.inputDb));
            wet.makeCopyOf(dry);
        }
        for(size_t index=append?p.regions.size()-1:0;index<p.regions.size();++index){
            const auto& r=p.regions[index];
            if(p.masterMix==0)break;
            if(r.bypass||r.amount<=0)continue;
            if((r.fx==1?r.v[4]:r.v[0])<=0)continue;
            Buffer preserved;
            int start=lead+r.a-tail(r,rate),length=r.b-r.a+tail(r,rate)+postTail(r,rate);
            if(r.channel||r.amount<100){
                preserved.setSize(2,length);
                for(int c=0;c<2;c++)preserved.copyFrom(c,0,wet,c,start,length);
            }
            if(r.fx>=5)texture(wet,r,rate,lead);
            else if(r.fx==4)octaveUp(wet,r,rate,lead);
            else if(r.fx==3)throwvox(wet,r,rate,lead);
            else if(r.fx==2)stuffer(wet,r,rate,lead);
            else if(r.fx==1)demon(wet,r,rate,lead);
            else {backverbPost(wet,r,rate,lead);backverb(wet,r,rate,lead);}
            if(r.channel||r.amount<100)for(int c=0;c<2;c++){
                if(r.channel&&r.channel!=c+1)wet.copyFrom(c,start,preserved,c,0,length);
                else if(r.amount<100)for(int i=0;i<length;i++){
                    float original=preserved.getSample(c,i);
                    auto& x=wet.getWritePointer(c)[start+i];
                    x=original+(x-original)*r.amount*.01f;
                }
            }
        }
        if(p.masterMix!=100){float mix=p.masterMix*.01f;for(int c=0;c<2;c++)for(int i=0;i<wet.getNumSamples();i++){float x=dry.getSample(c,i);wet.setSample(c,i,x+(wet.getSample(c,i)-x)*mix);}}
        if(p.outputDb!=0){float gain=Decibels::decibelsToGain(p.outputDb);wet.applyGain(gain);dry.applyGain(gain);}
        for(auto& channel:rms)channel.resize(16384);
        peaks.resize(16384);for(auto& v:stereoPeaks)v.resize(16384);
        for(int i=0;i<wet.getNumSamples();i++)for(int c=0;c<2;c++){
            auto& y=wet.getWritePointer(c)[i];
            if(!std::isfinite(y))y=0;
            auto& a=peaks[static_cast<size_t>(i)*peaks.size()/wet.getNumSamples()];
            rms[c][size_t(i)*16384/wet.getNumSamples()]+=y*y;
            a=jmax(a,std::abs(y));auto& ch=stereoPeaks[c][static_cast<size_t>(i)*peaks.size()/wet.getNumSamples()];ch=jmax(ch,std::abs(y));
        }
        for(auto& channel:rms)for(size_t i=0;i<16384;i++){
            size_t n=wet.getNumSamples();
            auto count=((i+1)*n+16383)/16384-(i*n+16383)/16384;
            channel[i]=std::sqrt(channel[i]/float(jmax(size_t(1),count)));
        }
    }
};
}
