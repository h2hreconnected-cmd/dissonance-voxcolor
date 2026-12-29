#pragma once
#include "About.h"
namespace vox {
struct DissonanceLookAndFeel final : juce::LookAndFeel_V4 {
    void drawTooltip(Graphics& g,const String& tip,int width,int height) override {
        auto box=Rectangle<float>(0,0,float(width),float(height)).reduced(.5f);
        g.setColour(Colour(0xff19181f));g.fillRoundedRectangle(box,5);
        g.setColour(Colour(0xff776890));g.drawRoundedRectangle(box,5,1);
        g.setColour(Colour(0xfff3effc));
       #if JUCE_WINDOWS
        g.setFont(Font(FontOptions("Segoe UI",14.f,Font::plain)));
       #else
        g.setFont(Font(FontOptions(14.f)));
       #endif
        g.drawFittedText(tip,5,2,width-10,height-4,Justification::centred,3);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& slider) override {
        auto b=Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(8);
        float r=jmax(8.f,jmin(b.getWidth(),b.getHeight())*.5f), cx=b.getCentreX(),cy=b.getCentreY();
        auto accent=slider.findColour(Slider::rotarySliderFillColourId);
        Path track,active;
        track.addCentredArc(cx,cy,r,r,0,start,end,true);
        active.addCentredArc(cx,cy,r,r,0,start,start+pos*(end-start),true);
        g.setColour(Colour(0xff453b50));g.strokePath(track,PathStrokeType(2.f));
        g.setColour(accent);g.strokePath(active,PathStrokeType(2.f));
        g.setColour(accent.withAlpha(.13f));g.strokePath(active,PathStrokeType(5.f));
        auto rim=Rectangle<float>(cx-r+4,cy-r+4,2*r-8,2*r-8);
        g.setColour(Colour(0xff050507));g.fillEllipse(rim.translated(0,2));
        g.setGradientFill(ColourGradient(Colour(0xff38373c),cx,cy-r,Colour(0xff151519),cx,cy+r,false));
        g.fillEllipse(rim);g.setColour(Colour(0xff08080b));g.drawEllipse(rim,1.5f);
        g.setColour(Colours::white.withAlpha(.09f));g.drawEllipse(rim.reduced(2),1.f);
        float a=start+pos*(end-start);
        g.setColour(Colours::white);g.drawLine(cx+std::sin(a)*(r-14),cy-std::cos(a)*(r-14),cx+std::sin(a)*(r-7),cy-std::cos(a)*(r-7),1.5f);
    }
    static Colour keyColour(const String& id){
        if(id=="PLAY")return Colour(0xff89f5ab);
        if(id=="PAUSE")return Colour(0xffffcc65);
        if(id=="CAPTURE")return Colour(0xffff526c);
        if(id=="SYNC")return Colour(0xff7aceff);
        return Colour(0xffc7a6fa);
    }
    static void drawGlyph(Graphics& g,int kind,int x,int y){
        // Nine columns, seven rows. Bits are painted at twice the design pixel size.
        static constexpr unsigned rows[12][7]={
            {124,130,313,68,146,40,16}, // reflected waves
            {257,387,238,254,84,56,16}, // horns
            {24,24,219,219,219,195,195},
            {4,34,17,273,17,34,4},
            {16,56,146,471,146,146,146},
            {511,257,365,257,381,325,511},
            {238,273,273,273,170,170,238},
            {384,448,192,96,55,31,14},
            {1,1,5,5,21,85,341},
            {146,84,56,511,56,84,146},
            {0,96,144,273,10,4,0},
            {17,51,119,255,119,51,17}
        };
        for(int j=0;j<7;j++)for(int i=0;i<9;i++)
            if(rows[kind][j]&(256u>>i))g.fillRect(x+2*i,y+2*j,2,2);
    }
    void drawButtonText(Graphics& g,TextButton& b,bool hover,bool down) override {
        auto id=b.getButtonText();
        Graphics::ScopedSaveState save(g);
        if(down)g.addTransform(AffineTransform::translation(0,1));
        if(b.getHeight()>40)for(int i=0;i<12;i++){
            if(id!=effectTitle(i))continue;
            g.setColour(effectInk(i));
            drawGlyph(g,i,b.getWidth()/2-9,9);
            g.setColour(b.getToggleState()?effectInk(i).brighter(.3f):Colour(0xfff5f4fa));
            g.setFont(12.f);
            g.drawFittedText(id,3,23,b.getWidth()-6,17,Justification::centred,1);
            return;
        }
        auto bounds=b.getLocalBounds().toFloat();
        g.setColour(Colours::white.withAlpha(b.isEnabled()?0.92f:0.35f));
        Path p;
        if(id=="PLAY"||id=="PAUSE")g.setColour(keyColour(id).withAlpha(b.isEnabled()?1.f:.35f));
        if(id=="PLAY"){p.startNewSubPath(8,5);p.lineTo(19,12);p.lineTo(8,19);p.closeSubPath();}
        else if(id=="PAUSE"){p.addRectangle(7,5,3,14);p.addRectangle(14,5,3,14);}
        else if(id=="STOP"){p.addRectangle(6,6,12,12);}
        else if(id=="CAPTURE"){g.setColour(Colour(0xffef657d));p.addEllipse(5,5,14,14);}
        else if(id=="SELECT"){p.startNewSubPath(5,3);p.lineTo(19,12);p.lineTo(12,13);p.lineTo(9,20);p.closeSubPath();}
        else if(id=="PAINT"){p.startNewSubPath(5,15);p.lineTo(15,5);p.lineTo(19,9);p.lineTo(9,19);p.lineTo(4,20);p.closeSubPath();}
        else if(id=="POWER"){p.addCentredArc(12,12,8,8,0,0.65f,5.63f,true);p.startNewSubPath(12,2);p.lineTo(12,11);}
        else if(id=="OPEN"){p.startNewSubPath(3,19);p.lineTo(3,6);p.lineTo(10,6);p.lineTo(12,9);p.lineTo(21,9);p.lineTo(18,19);p.closeSubPath();}
        else if(id=="SAVE"){p.addRectangle(4,4,16,16);p.addRectangle(8,4,8,6);p.addRectangle(8,14,8,6);}
        else if(id=="ABOUT"){p.addEllipse(3,3,18,18);p.startNewSubPath(12,10);p.lineTo(12,17);p.addEllipse(11,6,2,2);}
        else if(id=="SETTINGS"){p.addEllipse(5,5,14,14);p.addEllipse(10,10,4,4);for(int i=0;i<8;i++){float a=i*juce::MathConstants<float>::pi/4;p.startNewSubPath(12+7*std::cos(a),12+7*std::sin(a));p.lineTo(12+10*std::cos(a),12+10*std::sin(a));}}
        else if(id=="WAV"||id=="DRAG OUT"){p.startNewSubPath(12,3);p.lineTo(12,16);p.startNewSubPath(7,11);p.lineTo(12,16);p.lineTo(17,11);p.startNewSubPath(4,17);p.lineTo(4,21);p.lineTo(20,21);p.lineTo(20,17);}
        else if(id=="DELETE"){p.addRectangle(7,7,10,13);p.startNewSubPath(4,5);p.lineTo(20,5);p.startNewSubPath(9,3);p.lineTo(15,3);}
        else if(id=="SPLIT"){p.addEllipse(3,13,6,6);p.addEllipse(15,13,6,6);p.startNewSubPath(8,14);p.lineTo(19,3);p.startNewSubPath(16,14);p.lineTo(5,3);}
        else if(id=="LAYERS"){for(int y:{5,10,15}){p.startNewSubPath(3,y+3);p.lineTo(12,y);p.lineTo(21,y+3);p.lineTo(12,y+6);p.closeSubPath();}}
        else if(id=="UNDO"||id=="REDO"){p.startNewSubPath(9,5);p.lineTo(4,10);p.lineTo(9,15);p.startNewSubPath(4,10);p.lineTo(14,10);p.quadraticTo(22,10,19,19);if(id=="REDO")p.applyTransform(AffineTransform::scale(-1.f,1.f).translated(24,0));}
        else {juce::LookAndFeel_V4::drawButtonText(g,b,hover,down);return;}
        p.applyTransform(AffineTransform::translation(bounds.getCentreX()-12,bounds.getCentreY()-12));
        if(id=="PLAY"||id=="PAUSE"||id=="STOP"||id=="CAPTURE")g.fillPath(p);else g.strokePath(p,PathStrokeType(1.6f));
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool hover,bool down) override {
        auto bounds=b.getLocalBounds().toFloat().reduced(1.5f);
        bool card=b.getHeight()>40,on=b.getToggleState();
        auto accent=card?b.findColour(TextButton::buttonOnColourId):keyColour(b.getButtonText());
        float t=on?.29f:hover&&b.isEnabled()?.09f:0.f;
        auto top=Colour(0xff303035).interpolatedWith(accent,t);
        auto bottom=Colour(0xff141418).interpolatedWith(accent,t*.6f);
        if(!b.isEnabled()){top=Colour(0xff1a1a1f);bottom=Colour(0xff121215);}
        if(down)std::swap(top,bottom);
        g.setColour(Colours::black);g.fillRoundedRectangle(bounds.translated(0,1.5f),5);
        g.setGradientFill(ColourGradient(top,0,bounds.getY(),bottom,0,bounds.getBottom(),false));
        g.fillRoundedRectangle(bounds,5);
        g.setColour(on?accent.withAlpha(card?.95f:.55f):Colours::white.withAlpha(hover?.25f:.09f));
        g.drawRoundedRectangle(bounds,5,on&&card?1.6f:1.f);
        g.setColour(Colours::white.withAlpha(down?.03f:.12f));
        g.drawHorizontalLine(3,6.f,bounds.getRight()-5);
        if(card){
            if(on){g.setColour(accent.withAlpha(.14f));g.drawRoundedRectangle(bounds.reduced(2),4,3);}
            g.setColour(accent);
            g.fillRoundedRectangle(bounds.getCentreX()-18,4,36,2,1);
        }
    }
};

struct Panel final:juce::Component,FileDragAndDropTarget,private Timer {
    DissonanceLookAndFeel skin;
    PlaybackEngine& e;
    Project p;
    std::vector<Project> undo,redo;
    int version=0,selected=-1,clip=-1,brush=0,anchor=-1,tip=0,hit=0;
    int from=0,to=0,zoom=1,pan=0;
    bool snap=false;
    int savedRevision=-1; double lastAutosave=0;
    bool layers=false,select=false,gesture=false,dragging=false;
    int sizeMs=0;
    double lastDraft=0;
    Paint defaults[12]={{0,1,0},{0,1,1},{0,1,2},{0,1,3},{0,1,4},{0,1,5},{0,1,6},{0,1,7},{0,1,8},{0,1,9},{0,1,10},{0,1,11}};
    Colour fxColour(int k)const{return effectInk(k);}
    String fxName(int k)const{return effectTitle(k);}
    Colour violet{0xffc29bf9},red{0xffff7587},muted{0xffb3a8c7};
    Image face=ImageFileFormat::loadFrom(BinaryData::paint_png,BinaryData::paint_pngSize);
    Image horns=ImageFileFormat::loadFrom(BinaryData::horns_png,BinaryData::horns_pngSize);
    bool animate=true;
    std::array<std::optional<Paint>,12> savedBrush;
    void preview(Graphics& g){
        auto& r=fx();
        bool enabled=e.power&&!e.dry&&!r.bypass&&p.masterMix>0&&r.amount>0;
        float mix=enabled?r.v[brush==1?4:0]*.0001f*r.amount:0;
        float loud=animate?jmin(1.f,jmax(level[0],level[1])):0;
        double beat=e.bpm>0?e.bpm.load():r.bpm;
        float phase=animate?float(std::fmod(Time::getMillisecondCounterHiRes()*beat/60000.,1.)):0;
        auto ink=enabled?fxColour(brush):muted;
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(42,578,98,60);
        g.setImageResamplingQuality(Graphics::lowResamplingQuality);
        g.setOpacity(enabled?1.f:.46f);
        g.drawImage(brush==1?horns:face,42,580,98,55,0,0,256,144);
        // Keep the face clear. Draw each signature inside the right margin.
        if(mix>0){
            float strength=mix*(.65f+.35f*loud);
            auto dot=[&](int x,int y,float alpha){
                g.setColour(ink.withAlpha(jlimit(0.f,1.f,alpha*strength)));
                g.fillRect(119+x*3,582+y*3,3,3);
            };
            for(int j=0;j<6;j++){
                float u=j/5.f;
                int pulse=int(phase*6);
                switch(brush){
                    case 0: for(int k=0;k<3;k++)dot(j,3+k*4,1-u*.8f);break;
                    case 1: dot(j,6-std::abs(3-j),1);dot(j,7+std::abs(3-j),1);break;
                    case 2: for(int k=0;k<3;k++)dot(j,3+k*3,(j+pulse)%2?.25f:1.f);break;
                    case 3: dot(j,2+(j+pulse)%6*2,1-u*.7f);break;
                    case 4: dot(j,3+std::abs(3-j),1);dot(j,9+std::abs(3-j),.7f);break;
                    case 5: dot(j,7+roundToInt((1+r.v[2]*.03f)*std::sin(phase*6.28f+j)),1);break;
                    case 6: dot(1,4+j,1);dot(3+int(r.v[3]*.02f),4+j,.8f);break;
                    case 7: dot(j,3,1);dot(j,11,1);dot(2,4+j,.6f);break;
                    case 8: dot(j,12-roundToInt(10*std::pow(u,r.v[2])),1);break;
                    case 9: dot(j,7,1);dot(3,4+j,1);dot(j,4+j,.8f);dot(j,10-j,.8f);break;
                    case 10: dot(j,(j*7+pulse)%13,1);dot(j,(j*3+2*pulse)%13,.7f);break;
                    case 11: dot(std::abs(3-j),4+j,1);dot(2+std::abs(3-j),4+j,.8f);break;
                }
            }
        }
        g.setColour(ink.withAlpha(jlimit(0.f,1.f,.6f*mix*loud)));
        for(int x:{90,102})g.fillEllipse(float(x-3),604.f,6.f,4.f);
        for(int i=0;i<4;i++){
            float t=std::fmod(phase+i*.25f,1.f);
            g.setColour(ink.withAlpha((1-t)*mix));
            g.fillRect(112.f+6*t+std::sin(t*9)*3,624.f-39*t,3.f,3.f);
        }
        g.setColour(ink);
        for(int k=0;k<(brush==3?7:6);k++){
            auto& spec=params[brush][k];
            float value=jlimit(0.f,1.f,float((r.v[k]-spec.lo)/(spec.hi-spec.lo)));
            float height=2+value*14+mix*loud*8;
            g.fillRect(43.f+k*3,635-height,2.f,height);
        }
    }
    Image logo=ImageFileFormat::loadFrom(BinaryData::wordmark_png,BinaryData::wordmark_pngSize);
    std::map<String,std::unique_ptr<TextButton>> buttons;
    std::array<Slider,7> knobs;
    std::array<Slider,3> master;
    std::array<float,6> live{};
    std::array<float,2> level{};
    bool miniDrag=false;
    int miniEdge=0,miniStart=0,miniPan=0;
    Rectangle<int> mini{40,455,1120,28};
    std::unique_ptr<FileChooser> chooser;
    String message;
    About about;
    TooltipWindow tips{this,350};
    std::shared_ptr<Render> view;
    Rectangle<int> wave{40,174,1120,280};
    TextButton& btn(String id){return *buttons.at(id);}
    void add(String id,int x,int y,int w,std::function<void()> fn,String hint={}){
        auto& b=buttons[id];b=std::make_unique<TextButton>(id);
        b->setBounds(x,y,w,y==70?42:30);b->onClick=fn;
        static const std::map<String,String> ru={{"POWER",String::fromUTF8(u8"Включить или отключить обработку")},{"OPEN",String::fromUTF8(u8"Открыть WAV или сессию .dissonance")},{"SAVE",String::fromUTF8(u8"Сохранить сессию")},{"UNDO",String::fromUTF8(u8"Отменить действие")},{"REDO",String::fromUTF8(u8"Повторить действие")},{"LAYERS",String::fromUTF8(u8"Переключить отображение слоёв")},{"SETTINGS",String::fromUTF8(u8"Настройки")},{"ABOUT",String::fromUTF8(u8"О плагине")},{"CAPTURE",String::fromUTF8(u8"Начать или завершить запись входного сигнала")},{"PLAY",String::fromUTF8(u8"Воспроизвести")},{"PAUSE",String::fromUTF8(u8"Пауза")},{"STOP",String::fromUTF8(u8"Остановить")},{"WET",String::fromUTF8(u8"Переключить исходный и обработанный звук")},{"SYNC",String::fromUTF8(u8"Синхронизация с DAW")},{"NORM",String::fromUTF8(u8"Нормализовать исходный сигнал")},{"SELECT",String::fromUTF8(u8"Выбрать и переместить область")},{"PAINT",String::fromUTF8(u8"Нанести эффект на участок")},{"CLEAR FX",String::fromUTF8(u8"Удалить все эффекты")},{"WAV",String::fromUTF8(u8"Экспорт WAV")},{"DRAG OUT",String::fromUTF8(u8"Подготовить WAV для перетаскивания")},{"NEW",String::fromUTF8(u8"Создать новую сессию")},{"SPLIT",String::fromUTF8(u8"Разделить клип")},{"DELETE",String::fromUTF8(u8"Удалить выделенное")},{"ORDER",String::fromUTF8(u8"Изменить порядок обработки")},{"-",String::fromUTF8(u8"Отдалить")},{"+",String::fromUTF8(u8"Приблизить")},{"FIT",String::fromUTF8(u8"Показать всю дорожку")},{"MODE",String::fromUTF8(u8"Характер обработки")}};
        static const std::map<String,String> tools={
            {"SIZE",String::fromUTF8(u8"Длина мазка в миллисекундах или свободное рисование")},
            {"AMOUNT",String::fromUTF8(u8"Сила мазка независимо от баланса эффекта")},
            {"ANIM",String::fromUTF8(u8"Включить или остановить анимацию маскота")},
            {"PRESET",String::fromUTF8(u8"Сохранить, загрузить или сбросить настройки кисти")}
        };
        if(auto it=ru.find(id);it!=ru.end())b->setTooltip(it->second);
        else if(auto tool=tools.find(id);tool!=tools.end())b->setTooltip(tool->second);
        else b->setTooltip(hint);

        b->setColour(TextButton::buttonColourId,Colour(0xff2c233a));
        b->setColour(TextButton::buttonOnColourId,Colour(0xff704b99));
        addAndMakeVisible(*b);
    }
    void mark(String id,bool on){btn(id).setToggleState(on,dontSendNotification);}
    Paint& fx(){return selected>=0?p.regions[size_t(selected)]:defaults[brush];}
    void checkpoint(){
        if(undo.size()>=24)undo.erase(undo.begin());
        undo.push_back(p);redo.clear();
    }
    void cancelDrag(){
        pending=File{};
        btn("DRAG OUT").setButtonText("TO DAW");
    }
    void publish(){
        cancelDrag();
        e.submit(p);version=e.version();message.clear();refresh();
    }
    void resetSelection(){e.loop=false;selected=clip=-1;from=to=0;anchor=-1;}
    void history(std::vector<Project>& src,std::vector<Project>& dst){
        if(src.empty())return;
        dst.push_back(p);p=src.back();src.pop_back();resetSelection();publish();
    }
    int knobCount()const{return brush==3?7:brush==1?5:6;}
    int knobX(int i)const{return 242+(2*i+1)*910/(2*knobCount())-62;}
    void refresh(){
        auto& r=fx();
        btn("AMOUNT").setButtonText("AMT "+String(int(r.amount))+"%");
        btn("SIZE").setButtonText(sizeMs?"SIZE "+String(sizeMs):String("SIZE FREE"));
        master[0].setValue(p.inputDb,dontSendNotification);master[1].setValue(p.masterMix,dontSendNotification);master[2].setValue(p.outputDb,dontSendNotification);
        for(int i=0;i<7;i++){
            auto& s=knobs[i];auto& a=params[brush][i];
            s.setBounds(knobX(i),608,124,96);
            s.setVisible(i<knobCount());if(i==6&&brush!=3)continue;
            s.setRange(a.lo,a.hi,a.step);s.setTextValueSuffix(a.unit);
            s.setDoubleClickReturnValue(true,a.def);s.setTooltip(parameterHint(brush,i));
            s.setValue(r.v[i],dontSendNotification);
            s.setColour(Slider::rotarySliderFillColourId,fxColour(brush));
        }
        for(int k=5;k<12;k++)mark(fxName(k),brush==k);
        btn("MODE").setVisible(brush<5);btn("MODE").setButtonText(brush==0?StringArray{"PRE","POST","BOTH"}[r.mode]:brush==4?(r.mode?"HARMONY":"SOLO"):brush==3?StringArray{"MONO","STEREO","PING-PONG"}[r.mode]:brush==2?(r.reverse?"REVERSE":"FORWARD"):(r.v[5]?"DARK":"CLEAN"));
        mark("BACKVERB",!brush);mark("DEMON",brush==1);mark("STUFFERVOX",brush==2);mark("THROWVOX",brush==3);mark("OCTAVE UP",brush==4);mark("SELECT",select);mark("PAINT",!select);
        mark("L",r.channel==1);mark("L+R",r.channel==0);mark("R",r.channel==2);
        mark("NORM",p.norm);mark("LAYERS",layers);
        btn("UNDO").setEnabled(!undo.empty());btn("REDO").setEnabled(!redo.empty());
        btn("DELETE").setEnabled(selected>=0||clip>=0);btn("SPLIT").setEnabled(clip>=0);
        btn("ORDER").setEnabled(selected>=0&&p.regions.size()>1);
        btn("FX BYPASS").setEnabled(selected>=0);
        repaint();
    }
    Panel(Processor& proc):e(proc.engine),p(e.snapshot()),version(e.version()),about(proc.family){
        setLookAndFeel(&skin);
        setSize(1200,720);
        add("POWER",440,24,80,[this]{e.power=!e.power;e.stop();e.sync=false;});
        add("OPEN",528,24,76,[this]{choose(0);},"Open WAV or .dissonance");
        add("SAVE",612,24,72,[this]{choose(1);},"Save portable .dissonance session");
        add("UNDO",692,24,72,[this]{history(undo,redo);});
        add("REDO",772,24,72,[this]{history(redo,undo);});
        add("LAYERS",852,24,92,[this]{layers=!layers;refresh();},"Compact / layers");
        add("SETTINGS",952,24,108,[this]{settings();});
        add("ABOUT",1068,24,92,[this]{about.openFor(brush);});
        for(int i=0;i<12;i++){
            auto id=fxName(i);
            add(id,40+i*94,70,88,[this,i]{select=false;
                if(brush!=i||selected<0){selected=clip=-1;from=to=0;}
                brush=i;refresh();},effectDescription(i));
            btn(id).setColour(TextButton::buttonOnColourId,fxColour(i));
        }

        add("CAPTURE",40,490,98,[this]{record();},"Record mixer input, press again to finish");
        add("PLAY",144,490,70,[this]{if(!e.recording&&!e.busy()){e.sync=false;e.play();}});
        add("PAUSE",220,490,75,[this]{e.playing=false;e.sync=false;});
        add("STOP",301,490,65,[this]{if(e.recording)record();e.sync=false;e.stop();});
        add("WET",372,490,70,[this]{e.dry=!e.dry;},"Switch dry / wet monitor");
        add("SYNC",448,490,70,[this]{if(!e.recording){e.stop();e.sync=!e.sync;}},"Follow host from project zero");
        add("NORM",524,490,78,[this]{checkpoint();p.norm=!p.norm;publish();},"Normalize source peak before effects");
        add("SELECT",568,117,48,[this]{select=true;refresh();});
        add("PAINT",622,117,48,[this]{select=false;selected=clip=-1;from=to=0;refresh();});
        add("CLEAR FX",608,490,152,[this]{checkpoint();p.regions.clear();resetSelection();publish();});
        add("WAV",766,490,92,[this]{exportMenu(false);},"Save processed WAV");
        add("DRAG OUT",864,490,196,[this]{exportMenu(true);},"Choose range and tails, then drag the prepared WAV");
        add("NEW",1066,490,94,[this]{checkpoint();p=Project{};e.stop();resetSelection();publish();},"Clear the session (undoable)");
        add("SPLIT",40,532,70,[this]{split();});
        add("DELETE",116,532,80,[this]{removeSelection();});
        add("ORDER",202,532,84,[this]{
            if(selected<0)return;
            checkpoint();auto r=fx();p.regions.erase(p.regions.begin()+selected);
            if(selected==0){p.regions.push_back(r);selected=int(p.regions.size())-1;}
            else {p.regions.insert(p.regions.begin(),r);selected=0;}publish();
        },"Move selected region to first or last processing position");
        add("-",970,532,50,[this]{zoom=jmax(1,zoom/2);navigation();});
        add("+",1026,532,50,[this]{zoom=jmin(64,zoom*2);navigation();});
        add("FIT",1082,532,78,[this]{zoom=1;navigation();});
        for(int i=0;i<3;i++){
            auto& m=master[i];addAndMakeVisible(m);m.setBounds(300+i*155,532,150,30);
            m.setSliderStyle(Slider::LinearHorizontal);m.setTextBoxStyle(Slider::TextBoxRight,false,55,22);
            m.setRange(i==1?0:-24,i==1?100:12,i==1?1:.1);m.setTextValueSuffix(i==1?" %":" dB");
            m.setDoubleClickReturnValue(true,i==1?100:0);
            m.setTooltip(String::fromUTF8(std::array<const char*,3>{u8"Входной уровень",u8"Общий баланс эффектов",u8"Выходной уровень"}[i]));
            m.onDragStart=[this]{checkpoint();gesture=true;};m.onDragEnd=[this]{gesture=false;};
            m.onValueChange=[this,i]{if(!gesture)checkpoint();float v=float(master[i].getValue());if(i==0)p.inputDb=v;else if(i==1)p.masterMix=v;else p.outputDb=v;cancelDrag();e.submit(p);version=e.version();};
        }
        add("SNAP",40,117,90,[this]{snap=!snap;mark("SNAP",snap);},String::fromUTF8(u8"Привязка к сетке 1/16"));
        add("LOOP",136,117,90,[this]{if(to>from){e.loopA=from;e.loopB=to;e.loop=!e.loop;}else e.loop=false;mark("LOOP",e.loop);},String::fromUTF8(u8"Повтор выделенного участка"));
        add("FX BYPASS",232,117,120,[this]{if(selected>=0){checkpoint();fx().bypass=!fx().bypass;publish();}},String::fromUTF8(u8"Отключить выделенный эффект"));
        add("FADE",358,117,90,[this]{auto safe=SafePointer<Panel>(this);PopupMenu m;for(int v:{0,5,10,20,50,100})m.addItem(v+1,String(v)+" ms",true,fx().fadeMs==v);m.showMenuAsync(PopupMenu::Options().withTargetComponent(&btn("FADE")),[safe](int id){if(safe&&id){if(safe->selected>=0)safe->checkpoint();safe->fx().fadeMs=float(id-1);safe->publish();}});},String::fromUTF8(u8"Сглаживание границ эффекта"));
        add("RECOVER",454,117,100,[this]{auto safe=SafePointer<Panel>(this);auto dir=autosaveFile().getParentDirectory();auto files=dir.findChildFiles(File::findFiles,false,"*.dissonance");PopupMenu m;for(int i=0;i<files.size();i++)m.addItem(i+1,files[i].getLastModificationTime().formatted("%Y-%m-%d %H:%M:%S")+" "+files[i].getFileNameWithoutExtension().substring(0,8));m.showMenuAsync(PopupMenu::Options().withTargetComponent(&btn("RECOVER")),[safe,files](int id){if(safe&&id>0&&id<=files.size())safe->load(files[id-1],0);});},String::fromUTF8(u8"Восстановить автосохранение этой копии"));
        for(int ch=0;ch<3;ch++){
            int target=ch==0?1:ch==1?0:2;
            add(StringArray{"L","L+R","R"}[ch],980+60*ch,117,54,[this,target]{if(selected>=0)checkpoint();fx().channel=target;if(selected>=0)publish();else refresh();},String::fromUTF8(u8"Канал обработки"));
        }
        add("SIZE",42,676,93,[this]{sizeMs=sizeMs==0?50:sizeMs==50?100:sizeMs==100?250:sizeMs==250?500:0;refresh();});
        add("AMOUNT",138,676,96,[this]{
            if(selected>=0)checkpoint();
            fx().amount=fx().amount<=0?100:jmax(0.f,fx().amount-25);
            if(selected>=0)publish();else refresh();
        });
        add("ANIM",42,642,65,[this]{animate=!animate;mark("ANIM",animate);});
        mark("ANIM",true);
        add("PRESET",140,616,94,[this]{
            PopupMenu menu;
            menu.addItem(1,String::fromUTF8(u8"Сохранить кисть"),true);
            menu.addItem(2,String::fromUTF8(u8"Загрузить кисть"),savedBrush[brush].has_value());
            menu.addItem(3,String::fromUTF8(u8"Сбросить настройки"));
            auto safe=SafePointer<Panel>(this);
            const int kind=brush;
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&btn("PRESET")),
                [safe,kind](int id){
                    if(!safe||!id||safe->brush!=kind)return;
                    auto& slot=safe->savedBrush[kind];
                    auto& target=safe->fx();
                    if(id==1){slot=target;return;}
                    if(safe->selected>=0)safe->checkpoint();
                    auto source=id==2?slot.value_or(target):Paint(0,1,kind);
                    target.v=source.v;target.mode=source.mode;target.reverse=source.reverse;
                    target.fadeMs=source.fadeMs;target.amount=source.amount;
                    if(safe->selected>=0)safe->publish();else safe->refresh();
                });
        });
        add("MODE",110,646,124,[this]{if(selected>=0)checkpoint();if(brush==4)fx().mode=1-fx().mode;else if(brush==0||brush==3)fx().mode=(fx().mode+1)%3;else if(brush==2)fx().reverse=!fx().reverse;else fx().v[5]=fx().v[5]?0:1;publish();});
        for(int i=0;i<7;i++){
            auto& s=knobs[i];addAndMakeVisible(s);s.setBounds(242+130*i,608,124,96);
            s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(Slider::TextBoxBelow,false,104,21);
            s.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            s.onDragStart=[this]{gesture=true;if(selected>=0)checkpoint();};
            s.onDragEnd=[this]{gesture=false;};
            s.onValueChange=[this,i]{
                if(selected>=0&&!gesture)checkpoint();
                fx().v[i]=float(knobs[i].getValue());
                if(selected>=0){cancelDrag();e.submit(p);version=e.version();btn("UNDO").setEnabled(true);btn("REDO").setEnabled(false);}
            };
        }
        cancelDrag();btn("DRAG OUT").addMouseListener(this,false);
        addChildComponent(about);about.setBounds(getLocalBounds());about.setVisible(!proc.family.activated);
        refresh();startTimerHz(60);
    }
    ~Panel() override { stopTimer(); e.cancelAudition(); setLookAndFeel(nullptr); }
    MouseCursor pencilCursor(){
        Image img(Image::ARGB,32,32,true);Graphics g(img);
        Path p;p.startNewSubPath(3,28);p.lineTo(6,19);p.lineTo(23,2);p.lineTo(29,8);p.lineTo(12,25);p.closeSubPath();
        g.setColour(fxColour(brush));g.fillPath(p);g.setColour(Colours::white);g.strokePath(p,PathStrokeType(1.2f));
        return MouseCursor(img,3,28);
    }
    void mouseMove(const MouseEvent& ev) override {
        if(mini.contains(ev.getPosition())){int left=40+roundToInt(1120.*pan/total()),right=40+roundToInt(1120.*(pan+span())/total());setMouseCursor(MouseCursor(std::abs(ev.x-left)<8||std::abs(ev.x-right)<8?MouseCursor::LeftRightResizeCursor:MouseCursor::DraggingHandCursor));}else setMouseCursor(wave.contains(ev.getPosition())&&!select?pencilCursor():MouseCursor(MouseCursor::NormalCursor));
    }
    void mouseExit(const MouseEvent&) override {setMouseCursor(MouseCursor::NormalCursor);}
    void mouseWheelMove(const MouseEvent& ev,const MouseWheelDetails& wheel) override {
        if(!wave.contains(ev.getPosition()))return;
        if(ev.mods.isCtrlDown() || ev.mods.isCommandDown()){
            int focus=at(ev.x); double fraction=jlimit(0.,1.,(ev.x-40)/1120.);
            zoom=wheel.deltaY>0?jmin(64,zoom*2):jmax(1,zoom/2);
            pan=focus+lead()-roundToInt(fraction*span());navigation();repaint();
        }else if(ev.mods.isShiftDown()) {pan-=roundToInt(wheel.deltaY*span()*.25);navigation();repaint();}
    }
    File autosaveFile()const{
        return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("DISSONANCE/VOXPAINT/Recovery").getChildFile(recoveryId+".dissonance");
    }
    String recoveryId=Uuid().toString();
    void timerCallback()override{
        double now=Time::getMillisecondCounterHiRes();
        if(now-lastAutosave>=60000&&!e.recording&&!gesture&&p.size()&&savedRevision!=version){
            lastAutosave=now;auto f=autosaveFile();
            if(f.getParentDirectory().createDirectory().wasOk()){
                TemporaryFile temp(f);bool ok=false;
                {FileOutputStream out(temp.getFile());p.write(out);out.flush();ok=out.getStatus().wasOk();}
                if(ok&&temp.overwriteTargetFileWithTemporary())savedRevision=version;
            }
        }
        mark("LOOP",e.loop);mark("FX BYPASS",selected>=0&&fx().bypass);
        if(version!=e.version()){p=e.snapshot();version=e.version();resetSelection();undo.clear();redo.clear();refresh();}
        bool active=e.power&&(e.playing||e.sync||e.recording);
        for(int k=0;k<6;k++){float target=active?e.bands[k].load(std::memory_order_relaxed):0;live[k]+=(target-live[k])*(target>live[k]?.45f:.12f);}
        for(int k=0;k<2;k++){float target=active?e.meter[k].load(std::memory_order_relaxed):0;level[k]=jmax(target,level[k]*.91f);}
        auto next=e.view();
        if(view!=next){view=next;navigation();}
        if(e.recording&&(e.count>=e.capture.getNumSamples()||int(e.host.load())!=e.captureRate))record();
        for(auto id:{"POWER","NEW","OPEN","SAVE","PLAY","SYNC","DELETE","SPLIT","UNDO","REDO"})
            if(e.recording)btn(id).setEnabled(false);
        mark("CAPTURE",e.recording);mark("PLAY",e.playing);mark("SYNC",e.sync);mark("POWER",e.power);
        btn("WET").setButtonText(e.dry?"DRY":"WET");mark("WET",!e.dry);
        repaint();
    }
    int lead()const{return view?view->lead:0;}
    int total()const{return jmax(1,p.size()+lead()+(view?view->post:0));}
    int span()const{return jmax(1,total()/zoom);}
    int snapped(int a)const{if(!snap)return a;double bpm=e.bpm>0?e.bpm.load():120.;double step=p.rate*60./jlimit(20.,400.,bpm)/4.;return roundToInt(std::round(a/step)*step);}
    int at(int x)const{return pan-lead()+roundToInt(jlimit(0.,1.,(x-40)/1120.)*span());}
    float px(int sample)const{return 40+1120.f*(sample+lead()-pan)/span();}
    void navigation(){
        int last=total()-span();pan=jlimit(0,last,pan);
        repaint();
    }
    void record(){
        if(!e.recording){
            if(p.size()&&p.rate!=int(e.host.load())){message="Start a new session for this host rate";return;}
            if(p.size()>=limit||p.clips.size()>=256||!e.power){message="Check power and available space";return;}
            anchor=-1;e.startCapture(limit-p.size());return;
        }
        auto b=e.take();int n=e.count;
        for(auto id:{"POWER","NEW","OPEN","SAVE","PLAY","SYNC"})btn(id).setEnabled(true);
        refresh();
        if(n<1){message="No input blocks received";return;}
        if(!p.fits(p.size(),n)||p.clips.size()>=256||(p.size()&&p.rate!=e.captureRate)){message="Capture does not fit";return;}
        checkpoint();p.rate=e.captureRate;b->setSize(2,n,true);
        p.clips.push_back({b,p.size(),0,n});resetSelection();publish();
    }
    void choose(int action){
        bool save=action!=0;
        chooser=std::make_unique<FileChooser>(save?"Save":"Open",File{},action==2?"*.wav":save?"*.dissonance":"*.wav;*.dissonance");
        chooser->launchAsync(FileBrowserComponent::canSelectFiles|(save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode),
        [this,action](const FileChooser& fc){
            auto f=fc.getResult();if(f==File{})return;
            if(!action){load(f,p.size());return;}
            auto dest=f.withFileExtension(action==2?"wav":"dissonance");
            if(dest!=f&&dest.exists()){message="Choose a new name with extension";return;}
            TemporaryFile temp(dest);bool ok=false;
            if(action==1){
                FileOutputStream out(temp.getFile());p.write(out);out.flush();ok=out.getStatus().wasOk();
            }else ok=exportWav(temp.getFile());
            message=ok&&temp.overwriteTargetFileWithTemporary()?"Saved":"Save failed";
        });
    }
    bool isInterestedInFileDrag(const StringArray& paths)override{
        return !about.isVisible()&&paths.size()==1&&(paths[0].endsWithIgnoreCase(".wav")||paths[0].endsWithIgnoreCase(".dissonance"));
    }
    void filesDropped(const StringArray& paths,int x,int y)override{
        if(isInterestedInFileDrag(paths))load(File(paths[0]),p.size()&&wave.contains(x,y)?jmax(0,at(x)):p.size());
    }
    void load(File f,int start){
        if(e.recording){message="Stop capture first";return;}
        if(f.hasFileExtension("dissonance")){
            FileInputStream in(f);auto next=Project::read(in);
            if(!next){message="Invalid session";return;}
            checkpoint();p=*next;e.stop();
        }else{
            AudioFormatManager fm;fm.registerBasicFormats();
            std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
            message="Invalid WAV or project too long";
            if(!r||r->numChannels<1||r->numChannels>2||!(r->sampleRate>=8000&&r->sampleRate<=192000)||r->lengthInSamples<1||r->lengthInSamples>limit||p.clips.size()>=256)return;
            int n=int(r->lengthInSamples);
            if(!p.fits(start,n)){message="Overlap or length limit. Drop below wave to append";return;}
            if(p.size()&&p.rate!=int(r->sampleRate)){message="Match session sample rate or use NEW";return;}
            auto data=std::make_shared<Buffer>(2,n);
            if(!r->read(data.get(),0,n,0,true,true))return;
            if(r->numChannels==1)data->copyFrom(1,0,*data,0,0,n);
            checkpoint();p.rate=int(r->sampleRate);p.clips.push_back({data,start,0,n});
        }
        resetSelection();zoom=1;publish();
    }
    bool includeTail=true,selectionOnly=false;
    File pending;
    void settings(){
        PopupMenu menu;
        menu.addSectionHeader("WAV export");
        menu.addItem(24,"24-bit PCM",true,p.bits==24);
        menu.addItem(32,"32-bit float",true,p.bits==32);
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&btn("SETTINGS")),[safe=SafePointer<Panel>(this)](int id){
            if(safe&&id){safe->p.bits=id;safe->publish();}
        });
    }
    bool exportWav(File file){
        if(!view||e.busy()||view!=e.view()||!p.size())return false;
        int a=selectionOnly?from:0,b=selectionOnly?to:p.size();
        if(a>=b||b>p.size())return false;
        if(includeTail&&p.masterMix>0)for(auto& r:p.regions)
            if(r.a<(selectionOnly?to:p.size())&&r.b>(selectionOnly?from:0)){a=jmin(a,r.a-tail(r,p.rate));b=jmax(b,r.b+postTail(r,p.rate));}
        std::unique_ptr<FileOutputStream> stream=file.createOutputStream();
        if(!stream||!stream->openedOk())return false;
        stream->setPosition(0);stream->truncate();
        WavAudioFormat wav;
        std::unique_ptr<AudioFormatWriter> writer(wav.createWriterFor(stream.get(),double(p.rate),2u,p.bits,{},0));
        if(!writer)return false;
        stream.release();
        return writer->writeFromAudioSampleBuffer(view->wet,a+lead(),b-a)&&writer->flush();
    }
    void exportMenu(bool drag){
        if(anchor>=0||!p.size()||e.busy()||view!=e.view()){message="Load audio or wait for render";return;}
        PopupMenu m;
        m.addItem(1,"Full + tails");m.addItem(2,"Full / trim tails");
        m.addItem(3,"Selection + tails",to>from);m.addItem(4,"Selection / trim tails",to>from);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&btn(drag?"DRAG OUT":"WAV")),
        [safe=SafePointer<Panel>(this),drag](int id){
            if(!safe||!id)return;
            safe->includeTail=id%2==1;safe->selectionOnly=id>2;
            if(!drag){safe->choose(2);return;}
            auto dir=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("VOXPAINT Exports");
            if(dir.createDirectory().failed()){safe->message="Cannot create export folder";return;}
            auto f=dir.getNonexistentChildFile("VOXPAINT",".wav");
            if(safe->exportWav(f)){safe->pending=f;safe->message="Drag READY WAV into your DAW";safe->btn("DRAG OUT").setButtonText("READY WAV");}
            else safe->message="WAV export failed";
        });
    }
    void split(){
        if(clip<0||p.clips.size()>=256)return;
        auto c=p.clips[clip];int n=e.position-c.at;
        if(n<=0||n>=c.length){message="Seek within the clip first";return;}
        checkpoint();p.clips[clip].length=n;p.clips.push_back({c.data,c.at+n,c.offset+n,c.length-n});publish();
    }
    void editClip(int a,int b,int offset){
        auto old=p.clips[clip];
        if(b<=a||!p.fits(a,b-a,clip)||offset<0||offset+b-a>old.data->getNumSamples()){message="Invalid edit or overlap";return;}
        checkpoint();p.clips[clip]={old.data,a,offset,b-a};
        int delta=a-old.at+old.offset-offset;
        for(auto& r:p.regions)if(r.a>=old.at&&r.b<=old.end()){
            r.a=jmax(a,r.a+delta);r.b=jmin(b,r.b+delta);
        }
        prune();publish();
    }
    void prune(){
        auto& rs=p.regions;
        for(auto& r:rs)r.b=jmin(p.size(),r.b);
        rs.erase(std::remove_if(rs.begin(),rs.end(),[](auto& r){return r.a>=r.b;}),rs.end());
        resetSelection();
    }
    void removeSelection(){
        if(selected<0&&clip<0)return;
        checkpoint();
        if(selected>=0)p.regions.erase(p.regions.begin()+selected);
        else{
            auto c=p.clips[clip];p.clips.erase(p.clips.begin()+clip);
            for(auto& r:p.regions)if(r.a>=c.at&&r.b<=c.end())r.b=r.a;
        }
        prune();publish();
    }
    void mouseDown(const MouseEvent& ev)override{
        if(ev.eventComponent!=this)return;
        if(!p.size()||e.recording)return;
        if(mini.contains(ev.getPosition())){
            miniDrag=true;miniStart=ev.x;miniPan=pan;
            int left=40+roundToInt(1120.*pan/total()),right=40+roundToInt(1120.*(pan+span())/total());
            miniEdge=std::abs(ev.x-left)<8?-1:std::abs(ev.x-right)<8?1:0;
            if(ev.x<left||ev.x>right){pan=roundToInt((ev.x-40)*total()/1120.)-span()/2;navigation();miniPan=pan;miniEdge=0;}
            return;
        }
        if(ev.y>=147&&ev.y<174){e.seek(at(ev.x));return;}
        if(!wave.contains(ev.getPosition()))return;
        anchor=tip=jlimit(0,p.size(),snapped(at(ev.x)));hit=0;
        selected=clip=-1;
        if(ev.mods.isRightButtonDown()){
            for(int i=int(p.regions.size())-1;i>=0;i--){
                auto& r=p.regions[i];
                if(anchor<r.a||anchor>=r.b||(r.channel==1&&ev.y>=316)||(r.channel==2&&ev.y<316))continue;
                checkpoint();p.regions.erase(p.regions.begin()+i);resetSelection();publish();return;
            }
            anchor=-1;refresh();return;
        }
        if(select&&!ev.mods.isShiftDown()){
            if(ev.y<414){
                for(int i=int(p.regions.size())-1;i>=0;i--){
                    auto& r=p.regions[i];
                    if(anchor<r.a||anchor>r.b)continue;
                    if(layers&&ev.y<357&&r.fx!=jlimit(0,11,(ev.y-177)/15))continue;
                    selected=i;brush=r.fx;from=r.a;to=r.b;break;
                }
            }
            if(selected<0)for(int i=0;i<int(p.clips.size());i++){
                auto& c=p.clips[i];
                if(anchor>=c.at&&anchor<c.end()){clip=i;from=c.at;to=c.end();break;}
            }
            if(selected>=0||clip>=0)hit=std::abs(px(from)-ev.x)<7?1:std::abs(px(to)-ev.x)<7?2:3;
        }
        refresh();
    }
    void mouseDrag(const MouseEvent& ev)override{
        if(ev.eventComponent==&btn("DRAG OUT")&&pending.existsAsFile()&&ev.getDistanceFromDragStart()>5){
            StringArray paths{pending.getFullPathName()};pending=File{};
            btn("DRAG OUT").setButtonText("TO DAW");
            DragAndDropContainer::performExternalDragDropOfFiles(paths,false,this);return;
        }
        if(miniDrag){
            int delta=roundToInt((ev.x-miniStart)*total()/1120.);
            if(!miniEdge)pan=miniPan+delta;
            else {int right=pan+span();int desired=jmax(1,span()+miniEdge*delta);zoom=jlimit(1,64,roundToInt(double(total())/desired));if(miniEdge<0)pan=right-span();miniStart=ev.x;}
            navigation();return;
        }
        if(anchor<0)return;
        tip=!select&&sizeMs?jmin(p.size(),anchor+roundToInt(p.rate*.001*sizeMs)):jmax(0,snapped(at(ev.x)));
        repaint();
        auto now=Time::getMillisecondCounterHiRes();
        if(!(e.playing||e.sync)||e.busy()||now-lastDraft<80||ev.getDistanceFromDragStart()<3)return;
        Project trial=p;
        if(!select&&trial.regions.size()<256){
            auto stroke=defaults[brush];
            stroke.a=jmin(anchor,tip);stroke.b=jmin(p.size(),jmax(anchor,tip));
            if(stroke.a>=stroke.b)return;
            stroke.bpm=float(e.bpm>0?jlimit(20.,400.,e.bpm.load()):120.);
            trial.regions.push_back(stroke);
        }else if(select&&hit&&selected>=0){
            auto& stroke=trial.regions[size_t(selected)];
            if(hit!=2)stroke.a+=tip-anchor;
            if(hit!=1)stroke.b+=tip-anchor;
            if(stroke.a<0||stroke.a>=stroke.b||stroke.b>p.size())return;
        }else return;
        lastDraft=now;
        e.audition(std::move(trial),version);
    }
    void mouseUp(const MouseEvent& ev)override{
        if(miniDrag){miniDrag=false;return;}
        if(anchor<0)return;
        struct EndDraft {
            PlaybackEngine& engine;
            ~EndDraft(){engine.cancelAudition();}
        } endDraft{e};
        int start=anchor;anchor=-1;
        if(!select&&sizeMs)tip=jmin(p.size(),start+roundToInt(p.rate*.001*sizeMs));
        else if(ev.getDistanceFromDragStart()<3){
            int sample=at(ev.x);
            if(!select){
                from=to=0;
                if(ev.y<414)for(int i=int(p.regions.size())-1;i>=0;i--){
                    const auto& region=p.regions[size_t(i)];
                    if(sample<region.a||sample>=region.b)continue;
                    if(layers&&ev.y>=177&&ev.y<357){
                        if(region.fx!=(ev.y-177)/15)continue;
                    }else if(region.channel&&region.channel!=(ev.y<316?1:2))continue;
                    selected=i;brush=region.fx;from=region.a;to=region.b;break;
                }
                refresh();
            }
            e.seek(sample);return;
        }
        int d=tip-start;
        if(select&&hit){
            int a=hit==2?from:from+d,b=hit==1?to:to+d;
            if(clip>=0)editClip(a,b,p.clips[clip].offset+(hit==1?d:0));
            else if(selected>=0&&a>=0&&a<b&&b<=p.size()){checkpoint();fx().a=a;fx().b=b;from=a;to=b;publish();}
            return;
        }
        tip=jmin(p.size(),tip);from=jmin(start,tip);to=jmax(start,tip);
        if(!select&&to>from&&p.regions.size()<256){
            checkpoint();auto r=defaults[brush];if(brush>=2)r.bpm=float(e.bpm>0?jlimit(20.,400.,e.bpm.load()):120.);r.a=from;r.b=to;p.regions.push_back(r);
            selected=int(p.regions.size())-1;publish();
        }
    }
    void mouseDoubleClick(const MouseEvent& ev) override {if(mini.contains(ev.getPosition())){zoom=1;pan=0;navigation();}}
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff08080a));
        auto text=[&](String s,int x,int y,int w,float size=14.f){
            g.setFont(size);g.drawText(s,x,y,w,26,Justification::centred);
        };
        g.drawImage(logo,Rectangle<float>(13,0,234,76));
        g.setColour(violet);text("VOXPAINT",220,13,165,25);text("S P I Z D I L   E D I T I O N",220,36,165,10);
        text(e.bpm>0?String(e.bpm.load(),0)+" BPM":"A05",368,24,68,12);
        g.setColour(Colour(0xff141419));g.fillRoundedRectangle(wave.toFloat(),6);
        g.setColour(Colours::white.withAlpha(.025f));
        for(int x=50;x<1160;x+=10)g.drawVerticalLine(x,175,414);
        for(int y=186;y<414;y+=10)g.drawHorizontalLine(y,40,1160);
        for(int i=0;i<=8;i++){
            int x=40+140*i;g.setColour(muted);text(String(double(at(x))/p.rate,2)+" s",x-40,147,80,10);
            g.setColour(Colour(0xff322840));g.drawVerticalLine(x,174,454);
        }
        g.saveState();g.reduceClipRegion(wave);
        auto area=[&](int a,int b,int y,int h){return Rectangle<float>(px(a),float(y),jmax(1.f,px(b)-px(a)),float(h));};
        int index=0;
        for(auto& r:p.regions){
            auto c=r.bypass?muted:fxColour(r.fx);
            int top=r.channel==2?316:174,bottom=r.channel==1?316:414;
            g.setColour(c.withAlpha(index==selected?.22f:.085f));g.fillRect(area(r.a,r.b,top,bottom-top));
            g.setColour(c.withAlpha(.075f));g.fillRect(area(r.a-tail(r,p.rate),r.a,jmax(top,220),bottom-jmax(top,220)));g.fillRect(area(r.b,r.b+postTail(r,p.rate),jmax(top,220),bottom-jmax(top,220)));
            g.setColour(c.withAlpha(.8f));float dash[]{3,5};
            for(int x:{r.a,r.b})g.drawDashedLine(Line<float>(px(x),float(top),px(x),float(bottom)),dash,2);
            auto bar=area(r.a,r.b,layers?177+r.fx*15:top+4,layers?14:3);
            if(index==selected)g.drawRect(area(r.a,r.b,top,bottom-top),1.5f);
            if(!layers&&bar.getWidth()>58){
                auto label=area(r.a,r.b,top+8,18).reduced(4,0);
                label=label.withSizeKeepingCentre(jmin(label.getWidth(),128.f),18.f);
                g.setColour(Colour(0xf0111117));g.fillRoundedRectangle(label,4);
                g.setColour(c);g.drawRoundedRectangle(label,4,1);
                g.setFont(12.f);
                String caption=fxName(r.fx);
                if(bar.getWidth()>130)caption+=r.bypass?String("  OFF"):String("   ")+String(int(r.v[r.fx==1?4:0]))+"%";
                g.drawFittedText(caption,label.reduced(3,0).toNearestInt(),Justification::centred,1);
            }
            g.fillRoundedRectangle(bar,2);
            if(layers){g.setColour(Colours::black);g.drawText(String(index+1)+(" "+fxName(r.fx)),bar,Justification::centred);}
            index++;
        }
        if(view&&!view->peaks.empty()){
            float mid=316;
            g.setColour(Colour(0xff514b59));g.drawHorizontalLine(316,40.f,1160.f);
            for(int ch=0;ch<2;ch++){
                Path contours[6];
                for(int i=0;i<1120;i++){
                    int lo=jlimit(0,16383,int((pan+span()*i/1120.)*16384/total()));
                    int hi=jlimit(lo+1,16384,int((pan+span()*(i+1)/1120.)*16384/total()));
                    float peak=0,energy=0;
                    for(int bin=lo;bin<hi;bin++){
                        peak=jmax(peak,view->stereoPeaks[ch][bin]);
                        energy=jmax(energy,view->rms[ch][bin]);
                    }
                    for(int k=0;k<6;k++){
                        float t=k*.2f;
                        float amp=jmin(1.f,peak*(1-t)+energy*t);
                        float y=mid+(ch?1:-1)*std::sqrt(amp)*(95-12*k);
                        if(i)contours[k].lineTo(40.f+i,y);
                        else contours[k].startNewSubPath(40.f,y);
                    }
                }
                auto draw=[&](Colour tint){
                    g.setColour(tint.withAlpha(.13f));
                    g.strokePath(contours[0],PathStrokeType(4.f));
                    g.setColour(tint.withAlpha(.24f));
                    g.strokePath(contours[5],PathStrokeType(3.f));
                    for(auto& line:contours){
                        g.setColour(tint.withAlpha(.76f));
                        g.strokePath(line,PathStrokeType(1.f));
                    }
                };
                draw(violet);
                for(auto& r:p.regions){
                    if(r.bypass||(r.channel&&r.channel!=ch+1))continue;
                    g.saveState();
                    if(g.reduceClipRegion(area(r.a,r.b,ch?316:220,96).toNearestInt()))draw(fxColour(r.fx));
                    g.restoreState();
                }
                g.setColour(Colours::white);g.setFont(13.f);
                g.drawText(ch?"R":"L",42,ch?389:222,18,18,Justification::centred);
            }
        }
        for(int i=0;i<int(p.clips.size());i++){
            auto& c=p.clips[i];auto box=area(c.at,c.end(),418,28);
            g.setColour(i==clip?violet:Colour(0xff453657));g.fillRoundedRectangle(box.reduced(1),5);
            g.setColour(i==clip?Colours::black:Colours::white);g.drawText("CLIP "+String(i+1),box,Justification::centred);
        }
        if(e.recording){
            g.setColour(red);
            int n=e.count.load(), left=jmax(0,n-e.captureRate*6);
            for(int x=0;x<1120;x++){
                int start=left+int((n-left)*(x/1120.));
                int end=left+int((n-left)*((x+1)/1120.));
                if(end<=start)continue;
                float h=jmin(90.f,90*e.capture.getMagnitude(start,end-start));
                g.drawVerticalLine(x+40,316-h,316+h);
            }
        }else if(!p.size()){g.setColour(violet);text("DROP WAV   /   CAPTURE",300,300,600,23);}
        if(anchor>=0||(select&&selected<0&&to>from)){
            g.setColour((!select?(fxColour(brush)):Colours::white).withAlpha(.18f));
            g.fillRect(anchor>=0?area(jmin(anchor,tip),jmax(anchor,tip),174,240):area(from,to,174,240));
        }
        g.setColour(Colours::white);g.drawVerticalLine(int(px(e.position)),174,454);
        if(p.size()){
            float cursorX=px(e.position);
            Path marker;marker.addTriangle(cursorX-6,174,cursorX+6,174,cursorX,181);
            g.fillPath(marker);
        }
        g.restoreState();
        g.setColour(Colour(0xff191423));g.fillRoundedRectangle(mini.toFloat(),5);
        if(view&&!view->peaks.empty()){
            // Colour the overview in project time, independently of zoom and pan.
            std::array<int,1120> colours;
            colours.fill(-1);
            for(const auto& region:p.regions){
                if(region.bypass)continue;
                int left=jlimit(0,1120,int(1120.*(region.a+lead())/total()));
                int right=jlimit(left,1120,roundToInt(1120.*(region.b+lead())/total()));
                std::fill(colours.begin()+left,colours.begin()+right,region.fx);
            }
            int previous=-2;
            for(int i=0;i<1120;i++){
                if(previous!=colours[i]){
                    previous=colours[i];
                    g.setColour((previous<0?violet:fxColour(previous)).withAlpha(.84f));
                }
                int lo=int(i*view->peaks.size()/1120);
                int hi=int((i+1)*view->peaks.size()/1120);
                float peak=*std::max_element(view->peaks.begin()+lo,view->peaks.begin()+hi);
                float h=.5f+10*std::sqrt(jlimit(0.f,1.f,peak));
                g.drawVerticalLine(40+i,469-h,469+h);
            }
        }
        Rectangle<float> viewport(40+1120.f*pan/total(),457,1120.f*span()/total(),24);
        g.setColour(violet.withAlpha(.15f));g.fillRoundedRectangle(viewport,4);
        g.setColour(violet);g.drawRoundedRectangle(viewport,4,1);
        for(float x:{viewport.getX()+3,viewport.getRight()-3})g.drawLine(x,462,x,476,1.5f);
        g.setColour(muted);
        String state=e.recording?"REC  "+String(double(e.count)/e.captureRate,2):e.busy()?String("Rendering..."):message.isNotEmpty()?message:
            String(double(e.position)/p.rate,2)+" s   /   "+String(p.rate)+" Hz   /   "+String(p.bits)+" bit   /   "+String(int(p.regions.size()))+" FX";
        text(state,680,117,290,11);
        for(int i=0;i<3;i++)text(StringArray{"INPUT","MASTER MIX","OUTPUT"}[i],300+i*155,514,95,10);
        for(int c=0;c<2;c++){float db=Decibels::gainToDecibels(level[c],-60.f);float w=150*jlimit(0.f,1.f,(db+60)/60);
            g.setColour(Colour(0xff28252e));g.fillRect(785,535+c*12,150,7);
            for(int i=0;i<30;i++){
                Colour segment=i>=28?red:i>=22?Colour(0xffffd875):Colour(0xff89f5ab);
                g.setColour(segment.withAlpha(w>i*5?1.f:.08f));
                g.fillRect(785+i*5,535+c*12,4,7);
            }
            g.setColour(muted);g.setFont(9.f);g.drawText(c?"R":"L",770,531+c*12,12,15,Justification::centred);
        }
        g.setGradientFill(ColourGradient(Colour(0xff1a191e),40,575,Colour(0xff101014),40,711,false));
        g.fillRoundedRectangle(40,575,1120,136,8);
        g.setColour(Colours::white.withAlpha(.11f));g.drawRoundedRectangle(40,575,1120,136,8,1);
        g.setColour(fxColour(brush));preview(g);text(fxName(brush),140,580,94,14);
        g.setColour(selected>=0?Colours::white:muted);
        text(selected>=0?"EDIT #"+String(selected+1):"NEW BRUSH",140,595,94,12);
        g.setColour(fxColour(brush));
        for(int i=0;i<knobCount();i++)text(params[brush][i].name,knobX(i),581,124,14);
    }
};
struct Editor final:AudioProcessorEditor {
    Panel panel;
    Editor(Processor& p):AudioProcessorEditor(p),panel(p){
        addAndMakeVisible(panel);setResizable(true,true);setResizeLimits(800,480,2400,1440);
        getConstrainer()->setFixedAspectRatio(1200./720);setSize(1200,720);
    }
    void resized()override{panel.setTransform(AffineTransform::scale(getWidth()/1200.f));}
};
}
