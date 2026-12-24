#include "../Source/Core/PlaybackEngine.h"
#include <iostream>
using namespace vox;
int main(){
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
    MemoryOutputStream out;p.write(out);
    MemoryInputStream in(out.getData(),out.getDataSize(),false);
    auto restored=Project::read(in);
    if(!restored||restored->regions.size()!=2||restored->size()!=24000)return 4;
    PlaybackEngine engine;engine.host=48000;engine.submit(*restored);
    for(int i=0;i<500&&engine.busy();i++)Thread::sleep(10);
    if(engine.busy()||!engine.view())return 5;
    Buffer buffer(2,512);engine.play();engine.seek(3000);engine.process(buffer,nullptr);
    if(engine.position!=3512||buffer.getMagnitude(0,512)<=0)return 6;
    engine.startCapture(512);engine.process(buffer,nullptr);
    auto recorded=engine.take();
    if(engine.count!=512||recorded->getSample(0,2)!=buffer.getSample(0,2))return 7;
    std::cout<<"Audio roundtrip OK\n";
}
