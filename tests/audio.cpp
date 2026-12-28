#include "../Source/Core/PlaybackEngine.h"
#include "../Source/UI/FXGuide.h"
#include <iostream>
using namespace vox;
int main(int argc,char** argv){
    if(argc>1){
        ScopedJuceInitialiser_GUI init;
        VST3PluginFormat format;
        OwnedArray<PluginDescription> types;
        format.findAllTypesForFile(types,String::fromUTF8(argv[1]));
        if(types.size()!=1)return 10;
        String error;
        auto plugin=format.createInstanceFromDescription(*types[0],48000.,512,error);
        if(!plugin){std::cerr<<error;return 11;}
        plugin->prepareToPlay(48000.,512);
        Buffer io(2,512);io.clear();MidiBuffer midi;
        plugin->processBlock(io,midi);
        MemoryBlock saved;plugin->getStateInformation(saved);
        if(!saved.getSize())return 12;
        plugin->setStateInformation(saved.getData(),int(saved.getSize()));
        std::unique_ptr<AudioProcessorEditor> editor(plugin->createEditorIfNeeded());
        if(!editor||editor->getWidth()<800)return 13;
        Image frame(Image::ARGB,editor->getWidth(),editor->getHeight(),true);
        Graphics graphics(frame);editor->paintEntireComponent(graphics,true);
        editor.reset();plugin->releaseResources();
        std::cout<<"VST3 load and editor OK";
        return 0;
    }
    if(parameterHint(0,0)!=String::fromUTF8(u8"\u0423\u0440\u043e\u0432\u0435\u043d\u044c \u0440\u0435\u0432\u0435\u0440\u0431\u0435\u0440\u0430\u0446\u0438\u0438"))return 90;
    for(int id=0;id<12;id++){
        auto russian=[](String hint){
            return hint.isNotEmpty()&&hint[0]>=0x410&&hint[0]<=0x44f&&!hint.containsChar(0xfffd);
        };
        if(!russian(effectDescription(id)))return 91;
        for(int k=0;k<(id==3?7:6);k++)if(!russian(parameterHint(id,k)))return 92;
    }
    Project p;
    auto d=std::make_shared<Buffer>(2,24000);d->clear();
    for(int i=3000;i<13000;i+=151)d->setSample(0,i,.5f);
    p.clips.push_back({d,0,0,24000});
    if(p.fits(10,100)||!p.fits(24000,30))return 1;
    p.norm=true;
    p.regions.emplace_back(2400,14000,0);
    Render back(p);
    if(back.lead<=0||back.wet.getMagnitude(0,back.lead)<1e-7f||back.dry.getMagnitude(0,back.dry.getNumSamples())!=1)return 2;
    p.regions.emplace_back(2400,14000,1);
    Render clean(p);p.regions.back().v[5]=1;Render dark(p);
    bool different=false;
    for(int i=0;i<24000;i++)
        if(std::abs(clean.wet.getSample(0,i+clean.lead)-dark.wet.getSample(0,i+dark.lead))>.0001f)different=true;
    if(!different)return 3;
    Project unity;auto u=std::make_shared<Buffer>(2,4096);
    for(int i=0;i<4096;i++){u->setSample(0,i,.13f*std::sin(i*.1f));u->setSample(1,i,.7f*std::cos(i*.07f));}
    unity.clips.push_back({u,0,0,4096});
    // Distinguish pitch shifting, doubling and band limiting from a gain-only change.
    for(int kind:{4,6,7}){
        Project tone;
        auto raw=std::make_shared<Buffer>(2,48000);
        for(int i=0;i<48000;i++)for(int c=0;c<2;c++){
            double t=6.283185307179586*i/48000;
            raw->setSample(c,i,float(.12*(kind==7?std::sin(100*t)+std::sin(1000*t)+std::sin(9000*t):std::sin(220*t))));
        }
        tone.clips.push_back({raw,0,0,48000});
        tone.regions.emplace_back(0,48000,kind);
        tone.regions[0].v[0]=100;
        Render processed(tone);
        auto magnitude=[&](int hz){
            double re=0,im=0;
            for(int i=12000;i<36000;i++){
                double phase=6.283185307179586*i*hz/48000;
                float y=processed.wet.getSample(0,i);
                re+=y*std::cos(phase);im+=y*std::sin(phase);
            }
            return std::hypot(re,im)/12000;
        };
        if(kind==4&&!(magnitude(440)>.025&&magnitude(440)>3*magnitude(220)))return 84;
        if(kind==7&&!(magnitude(1000)>.05&&magnitude(100)<.25*magnitude(1000)&&magnitude(9000)<.25*magnitude(1000)))return 87;
        if(kind==6){
            double side=0;
            for(int i=12000;i<36000;i++)side+=std::abs(processed.wet.getSample(0,i)-processed.wet.getSample(1,i));
            if(!(side>240))return 86;
        }
    }
    // Check the interior so a fade alone cannot pass as an active effect.
    for(int kind:{2,6})for(int ms:{10,50,100,500}){
        Project shortClip;
        int n=48*ms;
        auto raw=std::make_shared<Buffer>(2,n);
        for(int i=0;i<n;i++)for(int c=0;c<2;c++)
            raw->setSample(c,i,float(.25*std::sin(.027*i+.00001*i*i)));
        shortClip.clips.push_back({raw,0,0,n});
        shortClip.regions.emplace_back(0,n,kind);
        shortClip.regions.back().v[0]=100;
        Render result(shortClip);
        double energy=0,delta=0;
        for(int i=n/4;i<3*n/4;i++){
            float y=result.wet.getSample(0,i),x=raw->getSample(0,i);
            energy+=y*y;delta+=(y-x)*(y-x);
        }
        if(!(delta>n*.00001&&energy>n*.001))return 70+kind;
    }
    for(int kind=5;kind<12;kind++){
        Project trial=unity;
        trial.regions.emplace_back(128,3968,kind);
        auto& stroke=trial.regions.back();
        stroke.channel=1;
        Render full(trial);
        stroke.amount=50;
        Render half(trial);
        bool changed=false;
        for(int i=0;i<4096;i++){
            float x=u->getSample(0,i),y=full.wet.getSample(0,i);
            if(!std::isfinite(y)||!std::isfinite(half.wet.getSample(0,i)))return 60;
            if(half.wet.getSample(1,i)!=u->getSample(1,i))return 61;
            if((i<128||i>=3968)&&x!=y)return 62;
            if(std::abs(half.wet.getSample(0,i)-.5f*(x+y))>1.e-5f)return 63;
            changed|=std::abs(x-y)>1.e-4f;
        }
        if(!changed)return 64;
        MemoryOutputStream bytes;trial.write(bytes);
        MemoryInputStream input(bytes.getData(),bytes.getDataSize(),false);
        auto readBack=Project::read(input);
        if(!readBack||readBack->regions.size()!=1||readBack->regions[0].fx!=kind||
           readBack->regions[0].channel!=1||readBack->regions[0].amount!=50)return 65;
    }
    for(int fx=0;fx<12;fx++){unity.regions.emplace_back(0,4096,fx);unity.regions.back().v[fx==1?4:0]=0;}
    Render exact(unity);
    if(exact.lead||exact.post||exact.wet.getNumSamples()!=4096)return 31;
    for(int c=0;c<2;c++)for(int i=0;i<4096;i++)if(exact.wet.getSample(c,i)!=u->getSample(c,i))return 32;
    unity.masterMix=0;unity.inputDb=-6;unity.outputDb=6;Render masterUnity(unity);
    for(int c=0;c<2;c++)for(int i=0;i<4096;i++)if(std::abs(masterUnity.wet.getSample(c,i)-u->getSample(c,i))>1.e-6f)return 35;
    MemoryOutputStream ms;unity.write(ms);MemoryInputStream mi(ms.getData(),ms.getDataSize(),false);
    auto mp=Project::read(mi);if(!mp||mp->inputDb!=-6||mp->outputDb!=6||mp->masterMix!=0)return 36;
    unity.inputDb=unity.outputDb=0;unity.masterMix=100;
    unity.norm=true;Render normalized(unity);
    if(std::abs(normalized.dry.getMagnitude(1,4096)-1.f)>1.e-6f)return 33;
    unity.norm=false;for(auto& r:unity.regions)r.v[r.fx==1?4:0]=50;
    Render chain(unity);
    for(int c=0;c<2;c++)for(int i=0;i<chain.wet.getNumSamples();i++)if(!std::isfinite(chain.wet.getSample(c,i)))return 34;
    // Additive spatial FX must preserve an isolated dry impulse.
    Project gain;auto impulse=std::make_shared<Buffer>(2,48000);impulse->clear();
    impulse->setSample(0,12000,.25f);impulse->setSample(1,12000,-.125f);
    gain.clips.push_back({impulse,0,0,48000});
    for(int fx:{0,3})for(float mix:{25.f,50.f,100.f}){
        gain.regions.clear();gain.regions.emplace_back(10000,14000,fx);
        auto& r=gain.regions.back();r.v[0]=mix;r.fadeMs=0;
        if(fx==0)r.v[3]=0;
        Render additive(gain);
        for(int c=0;c<2;c++)
            if(std::abs(additive.wet.getSample(c,additive.lead+12000)-impulse->getSample(c,12000))>1.e-6f)return 37+fx;
        int a=fx==0?0:additive.lead+14000;
        int b=fx==0?additive.lead+10000:additive.wet.getNumSamples();
        if(b<=a||additive.wet.getMagnitude(0,a,b-a)<=1.e-8f)return 41+fx;
    }
    // Harmony is the solo wet signal added to the unattenuated source.
    gain.regions.clear();gain.regions.emplace_back(0,48000,4);
    gain.regions.back().v[0]=100;gain.regions.back().fadeMs=0;
    gain.regions.back().mode=0;Render soloGain(gain);
    gain.regions.back().mode=1;Render harmonyGain(gain);
    for(int c=0;c<2;c++)for(int i=0;i<48000;i++)
        if(std::abs(harmonyGain.wet.getSample(c,i)-soloGain.wet.getSample(c,i)-impulse->getSample(c,i))>1.e-6f)return 45;
    Project tails=p;tails.norm=false;tails.regions.clear();tails.regions.emplace_back(0,24000,0);
    for(int mode=0;mode<3;mode++){
        auto& r=tails.regions.back();r.mode=mode;r.v[0]=100;
        Render t(tails);
        if((t.lead>0)!=(mode!=1)||(t.post>0)!=(mode!=0))return 46;
        if(t.lead&&t.wet.getMagnitude(0,0,t.lead)<=1.e-8f)return 47;
        if(t.post&&t.wet.getMagnitude(0,t.lead+24000,t.post)<=1.e-8f)return 48;
        MemoryOutputStream ts;tails.write(ts);MemoryInputStream ti(ts.getData(),ts.getDataSize(),false);
        auto tr=Project::read(ti);if(!tr||tr->regions[0].mode!=mode)return 49;
    }
    tails.regions.back().v[0]=0;Render noTail(tails);if(noTail.lead||noTail.post)return 50;
    Project stereo=unity;stereo.regions.clear();stereo.regions.emplace_back(0,4096,2);
    stereo.regions.back().v[0]=100;stereo.regions.back().v[4]=50;
    for(int target:{1,2}){
        stereo.regions.back().channel=target;Render isolated(stereo);int untouched=target==1?1:0;
        for(int i=0;i<4096;i++)if(isolated.wet.getSample(untouched,i)!=u->getSample(untouched,i))return 51;
        MemoryOutputStream cs;stereo.write(cs);MemoryInputStream ci(cs.getData(),cs.getDataSize(),false);
        auto cr=Project::read(ci);if(!cr||cr->regions[0].channel!=target)return 52;
    }
    Project st=p;st.norm=false;st.regions.clear();st.regions.emplace_back(0,24000,2);
    st.regions.back().v[0]=100;st.regions.back().bpm=120;Render chopped(st);
    if(chopped.wet.getNumSamples()!=24000||chopped.wet.getMagnitude(0,24000)>.50001f)return 20;
    st.regions.back().v[0]=0;Render bypass(st);
    for(int i=0;i<24000;i++)if(bypass.wet.getSample(0,i)!=bypass.dry.getSample(0,i))return 21;
    MemoryOutputStream ss;st.write(ss);MemoryInputStream si(ss.getData(),ss.getDataSize(),false);
    auto sr=Project::read(si);if(!sr||sr->regions[0].fx!=2)return 22;
    Project echo=p;echo.norm=false;echo.regions.clear();echo.regions.emplace_back(0,14000,3);
    echo.regions.back().v[0]=100;echo.regions.back().mode=2;Render delayed(echo);
    if(delayed.post<=0||delayed.wet.getMagnitude(1,24000,delayed.post)<=0)return 23;
    echo.regions.back().v[0]=0;Render silentEcho(echo);
    if(silentEcho.post!=0)return 24;
    for(int i=0;i<24000;i++)if(silentEcho.wet.getSample(0,i)!=silentEcho.dry.getSample(0,i))return 25;
    MemoryOutputStream es;echo.write(es);MemoryInputStream ei(es.getData(),es.getDataSize(),false);
    auto er=Project::read(ei);if(!er||er->regions[0].mode!=2)return 26;
    Project oct=p;oct.norm=false;oct.regions.clear();oct.regions.emplace_back(0,24000,4);
    oct.regions.back().v[0]=0;Render octDry(oct);
    for(int i=0;i<24000;i++)if(octDry.wet.getSample(0,i)!=octDry.dry.getSample(0,i))return 27;
    oct.regions.back().v[0]=100;oct.regions.back().mode=0;Render octSolo(oct);
    if(octSolo.wet.getNumSamples()!=24000)return 28;
    bool changed=false;for(int i=0;i<24000;i++)if(std::abs(octSolo.wet.getSample(0,i)-octSolo.dry.getSample(0,i))>1.e-5f)changed=true;
    if(!changed)return 29;
    MemoryOutputStream os;oct.write(os);MemoryInputStream oi(os.getData(),os.getDataSize(),false);
    auto op=Project::read(oi);if(!op||op->regions[0].fx!=4||op->regions[0].mode!=0)return 30;
    MemoryOutputStream out;p.write(out);
    MemoryInputStream in(out.getData(),out.getDataSize(),false);
    auto restored=Project::read(in);
    if(!restored||restored->regions.size()!=2||restored->size()!=24000)return 4;
    PlaybackEngine engine;engine.host=48000;engine.submit(*restored);
    for(int i=0;i<500&&engine.busy();i++)Thread::sleep(10);
    if(engine.busy()||!engine.view())return 5;
    Buffer buffer(2,512);engine.play();engine.seek(3000);engine.process(buffer,nullptr);
    if(engine.position!=3512||buffer.getMagnitude(0,512)<=0)return 6;
    Project preview=engine.snapshot();
    preview.regions.emplace_back(3000,6000,5);
    int revision=engine.version();
    engine.audition(preview,revision);
    for(int i=0;i<500&&engine.busy();i++)Thread::sleep(10);
    if(engine.busy()||engine.snapshot().regions.size()!=2||engine.version()!=revision)return 66;
    Render expected(preview);
    auto audition=engine.view();
    if(!audition||audition->lead!=expected.lead)return 67;
    for(int c=0;c<2;c++)for(int i=0;i<expected.wet.getNumSamples();i++)
        if(std::abs(audition->wet.getSample(c,i)-expected.wet.getSample(c,i))>1.e-5f)return 68;
    engine.cancelAudition();
    for(int i=0;i<500&&engine.busy();i++)Thread::sleep(10);
    if(engine.busy()||!engine.playing)return 69;
    engine.startCapture(512);engine.process(buffer,nullptr);
    auto recorded=engine.take();
    if(engine.count!=512||recorded->getSample(0,2)!=buffer.getSample(0,2))return 7;
    std::cout<<"Audio roundtrip OK\n";
}
