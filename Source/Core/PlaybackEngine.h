#pragma once
#include "../DSP/Render.h"
#include <condition_variable>
#include <thread>
#include <mutex>

namespace vox {
class PlaybackEngine {
    std::mutex model;
    std::condition_variable change;
    Project project;
    std::optional<Project> draft;
    std::shared_ptr<Render> baseRender;
    std::atomic<int> request{0};
    bool quit=false;
    std::atomic<int> revision{0},ready{0};
    CriticalSection audio;
    std::shared_ptr<Render> current,previous;
    int fadeLeft=0;
    double cursor=0;
    std::array<float,5> filterState{};

    void run(){
        std::unique_lock<std::mutex> guard(model);
        for(;;){
            change.wait(guard,[&]{return quit||ready!=request.load();});
            if(quit)return;
            int version=request;
            Project copy=draft?*draft:project;
            auto base=draft&&copy.regions.size()==project.regions.size()+1?baseRender:nullptr;
            guard.unlock();
            std::shared_ptr<Render> result;
            try { result=std::make_shared<Render>(copy,base.get()); } catch(...) {}
            guard.lock();
            if(version==request){
                if(!draft)baseRender=result;
                std::shared_ptr<Render> retired;
                const ScopedLock swap(audio);
                retired.swap(previous);
                bool reset=!current||!result||current->rate!=result->rate||
                    current->sourceLength!=copy.size();
                if(reset){cursor=result?-result->lead:0; playing=false;}
                else if(cursor<0) cursor=-result->lead;
                current.swap(result);
                fadeLeft=!reset&&(playing||sync)?256:0;
                if(fadeLeft)previous.swap(result);
                position=int(cursor);
                ready=version;
            }
        }
    }
public:
    std::atomic<bool> playing{false},dry{false},sync{false},power{true};
    std::atomic<bool> loop{false};
    std::atomic<int> loopA{0},loopB{0};
    std::atomic<int> position{0},count{0};
    std::atomic<double> bpm{0},host{44100};
    std::array<std::atomic<float>,6> bands{};
    std::array<std::atomic<float>,2> meter{};
    Buffer capture;
    int captureRate=0;
    std::atomic<bool> recording{false};
private:
    std::thread worker;
public:
    PlaybackEngine():worker([this]{run();}){}
    ~PlaybackEngine(){
        {std::lock_guard<std::mutex> g(model);quit=true;}
        change.notify_one();worker.join();
    }
    Project snapshot(){std::lock_guard<std::mutex> g(model);return project;}
    int version()const{return revision;}
    bool busy() const{return ready!=request.load();}
    void audition(Project temporary,int base){
        std::lock_guard<std::mutex> g(model);
        if(base!=revision||busy())return;
        draft=std::move(temporary);
        ++request;
        change.notify_one();
    }
    void cancelAudition(){
        std::lock_guard<std::mutex> g(model);
        if(!draft)return;
        draft.reset();
        ++request;
        change.notify_one();
    }
    void submit(const Project& p){
        {std::lock_guard<std::mutex> g(model);draft.reset();project=p;++revision;++request;}
        change.notify_one();
    }
    std::shared_ptr<Render> view(){const ScopedLock g(audio);return current;}
    void seek(int at){
        const ScopedLock g(audio);cursor=at;position=at;
    }
    void stop(){playing=false;auto v=view();seek(v?-v->lead:0);}
    void play(){
        const ScopedLock g(audio);
        if(!current||!current->wet.getNumSamples())return;
        if(cursor+current->lead>=current->wet.getNumSamples())cursor=-current->lead;
        playing=true;
    }
    void startCapture(int n){
        if(n<1||recording)return;
        Buffer temp(2,n);
        const ScopedLock g(audio);
        capture=std::move(temp);captureRate=int(host.load());count=0;
        playing=false;sync=false;recording=true;
    }
    std::shared_ptr<Buffer> take(){
        const ScopedLock g(audio);
        recording=false;
        return std::make_shared<Buffer>(std::move(capture));
    }
    void analyse(const Buffer& b){
        if(b.getNumChannels()==0||b.getNumSamples()==0)return;
        for(int c=0;c<2;c++){float p=b.getMagnitude(jmin(c,b.getNumChannels()-1),0,b.getNumSamples());meter[c].store(p,std::memory_order_relaxed);}
        constexpr float hz[5]={120,350,1000,3000,8000};
        float coeff[5],peak[6]={};float sr=float(jmax(8000.,host.load()));
        for(int k=0;k<5;k++)coeff[k]=1-std::exp(-6.283185f*jmin(hz[k],sr*.45f)/sr);
        for(int i=0;i<b.getNumSamples();i++){
            float x=.5f*(b.getSample(0,i)+b.getSample(jmin(1,b.getNumChannels()-1),i)),prev=0;
            for(int k=0;k<5;k++){filterState[k]+=coeff[k]*(x-filterState[k]);peak[k]=jmax(peak[k],std::abs(filterState[k]-prev));prev=filterState[k];}
            peak[5]=jmax(peak[5],std::abs(x-prev));
        }
        for(int k=0;k<6;k++)bands[k].store(peak[k],std::memory_order_relaxed);
    }
    void process(Buffer& out,AudioPlayHead* head){
        struct MeterScope { PlaybackEngine& e; Buffer& b; ~MeterScope(){e.analyse(b);} } scope{*this,out};
        auto time=head?head->getPosition():Optional<AudioPlayHead::PositionInfo>{};
        if(time&&time->getBpm())bpm=*time->getBpm();
        if(!power)return;
        const ScopedTryLock guard(audio);
        if(!guard.isLocked()){if(playing||sync)out.clear();return;}
        if(recording){
            int start=count,n=jmin(out.getNumSamples(),capture.getNumSamples()-start);
            if(n>0&&captureRate==int(host.load())){
                for(int c=0;c<2;c++)capture.copyFrom(c,start,out,jmin(c,out.getNumChannels()-1),0,n);
                count=start+n;
            }
            return;
        }
        if(!current||!current->wet.getNumSamples())return;
        auto& r=*current;
        bool follow=sync;
        if(follow){
            if(!time||!time->getIsPlaying()||!time->getTimeInSamples())return;
            cursor=double(*time->getTimeInSamples())*r.rate/host.load();
        }else if(!playing)return;
        auto& src=dry?r.dry:r.wet;
        out.clear();
        int n=src.getNumSamples();
        double step=r.rate/host.load();
        for(int i=0;i<out.getNumSamples();++i,cursor+=step){
            if(!follow&&loop&&loopB>loopA&&loopB<=r.sourceLength&&(cursor>=loopB||cursor<loopA))cursor=loopA;
            double pos=cursor+r.lead;
            if(pos<0)continue;
            if(pos>=n){playing=false;break;}
            int a=int(pos),b=jmin(a+1,n-1);
            for(int c=0;c<out.getNumChannels();c++){
                auto* x=src.getReadPointer(c);
                float sample=x[a]+float(pos-a)*(x[b]-x[a]);
                if(out.getNumChannels()==1){auto* right=src.getReadPointer(1);sample=.5f*(sample+right[a]+float(pos-a)*(right[b]-right[a]));}
                if(fadeLeft && previous){
                    auto& old=dry?previous->dry:previous->wet;
                    double u=cursor+previous->lead;
                    if(u>=0&&u<old.getNumSamples()){
                        auto read=[&](int ch){
                            int j=int(u);
                            auto* z=old.getReadPointer(ch);
                            return z[j]+float(u-j)*(z[jmin(j+1,old.getNumSamples()-1)]-z[j]);
                        };
                        float before=out.getNumChannels()==1?.5f*(read(0)+read(1)):read(c);
                        sample+=(before-sample)*(fadeLeft/256.f);
                    }
                }
                out.setSample(c,i,sample);
            }
            if(fadeLeft)--fadeLeft;
        }
        position=int(jlimit(double(-r.lead),double(n-r.lead),cursor));
    }
};
}
