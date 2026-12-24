#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include "Matrix.h"
#include "Core/PlaybackEngine.h"

namespace vox {
using namespace juce;
struct Session {
    PlaybackEngine playback;
    Matrix matrix;
    std::vector<float> peaks;
    String label = "Drop a WAV here";
    double rate = 1;
};

class Editor final : public AudioProcessorEditor, public FileDragAndDropTarget, private Timer {
    Session& session;
    Image logo = ImageFileFormat::loadFrom(BinaryData::wordmark_png, BinaryData::wordmark_pngSize);
    TextButton play{"PLAY"}, pause{"PAUSE"}, stop{"STOP"}, about{"ABOUT"};
    TooltipWindow tips{this,350};
    void timerCallback() override { repaint(); }
    void resized() override {
        auto place=[&](Component& c,int x,int y,int w,int h){c.setBounds(x*getWidth()/1200,y*getHeight()/720,w*getWidth()/1200,h*getHeight()/720);};
        place(play,40,568,90,25); place(pause,140,568,90,25); place(stop,240,568,90,25); place(about,730,25,80,28);
    }
    int brush = 0, anchor = -1, cursor = 0;
    bool layers = false;
    String error;
    const Colour violet{0xffbc94ef}, red{0xffff7186};
    const Rectangle<float> area{40,176,1120,350};
    Colour colour(int b) const { return b==0 ? violet : red; }
    Point<float> local(const MouseEvent& e) const {
        return {e.position.x*1200/getWidth(), e.position.y*720/getHeight()};
    }
    int sample(float x) const {
        return roundToInt(jlimit(0.f,1.f,(x-area.getX())/area.getWidth())*session.matrix.length);
    }

    void drawRegion(Graphics& g, Region r) {
        auto sampleScale = area.getWidth()/session.matrix.length;
        auto rect = area.withX(40+r.start*sampleScale).withWidth(jmax(1.f,(r.end-r.start)*sampleScale));
        auto c = colour(r.brush);
        g.setColour(c.withAlpha(.085f));
        g.fillRect(rect);
        g.setColour(c.withAlpha(.78f));
        float dash[]{3,5};
        for(auto x : {rect.getX(), rect.getRight()})
            g.drawDashedLine(Line<float>(x,176,x,526),dash,2);
        auto strip = rect.withY(180+(r.brush==0?0.f:layers?23.f:6.f)).withHeight(layers?19.f:4.f);
        g.fillRoundedRectangle(strip,2);
        if(layers && strip.getWidth()>90) {
            g.setColour(Colours::black);
            g.setFont(12.f);
            g.drawText(r.brush==0?"BACKVERB":"DEMON",strip,Justification::centred);
        }
    }

    void waveform(Graphics& g) {
        const auto& peaks=session.peaks;
        if(peaks.empty()) return;
        const float mid=layers?374.f:354.f;
        for(int k=0;k<6;++k) {
            Path p;
            p.startNewSubPath(40,mid);
            for(int side : {-1,1}) {
                float previous=mid;
                for(int j=0;j<1120;++j) {
                    int i=side<0?j:1119-j;
                    float sum=0;
                    for(int d=-10;d<=10;++d)
                        sum+=peaks[jlimit(0,1119,i+d)]*(11-std::abs(d));
                    float height=jmin(1.f,.85f*sum/121+.15f*peaks[i]);
                    float y=mid+side*height*140*(1-.145f*k);
                    float x=40.5f+i;
                    if(j==0) p.lineTo(x,y);
                    else p.quadraticTo(x+side,previous,x+.5f*side,(previous+y)*.5f);
                    previous=y;
                }
            }
            p.closeSubPath();
            g.setColour(violet.withAlpha(.049f));
            g.fillPath(p);
            g.setColour(violet.brighter(.28f).withAlpha(.86f));
            g.strokePath(p,PathStrokeType(1.15f));
        }
    }
public:
    Editor(AudioProcessor& owner, Session& s): AudioProcessorEditor(owner),session(s) {
        setResizable(true,true);
        setResizeLimits(800,480,2400,1440);
        getConstrainer()->setFixedAspectRatio(1200.0/720);
        for(auto* button : {&play,&pause,&stop,&about}) addAndMakeVisible(button);
        play.setTooltip("Preview imported audio"); pause.setTooltip("Pause preview"); stop.setTooltip("Stop and rewind");
        play.onClick=[this]{session.playback.play();}; pause.onClick=[this]{session.playback.pause();}; stop.onClick=[this]{session.playback.stop();};
        about.onClick=[] { AlertWindow::showMessageBoxAsync(AlertWindow::InfoIcon,"DISSONANCE VOXPAINT","SPIZDIL EDITION\nALPHA 02 - playback foundation\nDISSONANCE"); };
        setSize(1200,720); startTimerHz(30);
    }
    bool isInterestedInFileDrag(const StringArray& paths) override {
        return paths.size()==1 && paths[0].endsWithIgnoreCase(".wav");
    }
    void filesDropped(const StringArray& paths,int,int) override {
        if(!isInterestedInFileDrag(paths)) return;
        AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(File(paths[0])));
        error="Cannot read WAV (mono/stereo, max 12M frames)";
        repaint();
        if(!reader || reader->numChannels<1 || reader->numChannels>2 ||
           reader->sampleRate<=0 || reader->lengthInSamples<1 || reader->lengthInSamples>12000000) return;
        int n=static_cast<int>(reader->lengthInSamples);
        AudioBuffer<float> data(static_cast<int>(reader->numChannels),n);
        if(!reader->read(&data,0,n,0,true,true)) return;
        session.peaks=envelope(n,data.getNumChannels(),1120,
            [&](int c,int i){return data.getSample(c,i);});
        session.playback.load(std::move(data),reader->sampleRate);
        session.matrix.reset(n);
        session.rate=reader->sampleRate;
        session.label=File(paths[0]).getFileName();
        anchor=-1;
        cursor=0;
        error.clear();
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff100d17));
        g.addTransform(AffineTransform::scale(getWidth()/1200.f,getHeight()/720.f));
        auto label=[&](String t,int x,int y,int w,Colour c,float size=15.f) {
            g.setColour(c);
            g.setFont(size);
            g.drawText(t,x,y,w,32,Justification::centred);
        };
        auto white=Colour(0xffeee8f7), muted=Colour(0xffa69ab6);
        g.drawImage(logo,Rectangle<float>(12,0,244,80));
        label("VOXPAINT",230,12,170,violet,26);
        label("S P I Z D I L   E D I T I O N",230,36,170,muted,10);
        label("ALPHA 02 / DRY PREVIEW",450,23,330,muted,13);
        label("UNDO",820,23,90,session.matrix.regions.empty()?muted:white);
        label("REDO",910,23,90,session.matrix.redo.empty()?muted:white);
        label(layers?"LAYERS":"COMPACT",1000,23,160,violet);
        StringArray names{"BACKVERB","STUFFERVOX","THROWVOX","DEMON","OCTAVE UP"};
        for(int i=0;i<5;++i) {
            int x=40+i*226;
            bool locked=i!=0 && i!=3;
            auto c=locked?muted:colour(i);
            g.setColour(c.withAlpha(brush==i?.20f:.055f));
            g.fillRoundedRectangle(float(x),85,216,57,11);
            g.setColour(c.withAlpha(brush==i?.95f:.28f));
            g.drawRoundedRectangle(float(x),85,216,57,11,1);
            label(names[i]+(locked?"   /   LOCKED":""),x,98,216,c,locked?13.f:16.f);
        }
        g.setColour(Colour(0xff191423));
        g.fillRoundedRectangle(area,10);
        for(int i=0;i<=8;++i) {
            int x=40+140*i;
            g.setColour(Colour(0xff30263e));
            g.drawVerticalLine(x,176,526);
            if(session.matrix.length) label(String(i*session.matrix.length/session.rate/8,2)+"s",x-40,144,80,muted,12);
        }
        for(auto r:session.matrix.regions) drawRegion(g,r);
        if(anchor>=0) drawRegion(g,{jmin(anchor,cursor),jmax(anchor,cursor),brush});
        waveform(g);
        if(session.matrix.length) {
            g.setColour(white);
            g.drawVerticalLine(40+roundToInt(1120.0*(session.playback.isPlaying()?session.playback.position():cursor)/session.matrix.length),176,526);
        } else label("DROP WAV",400,336,400,white,24);
        label(error.isEmpty()?session.label:error,40,539,550,error.isEmpty()?white:red);
        label(String(int(session.matrix.regions.size()))+" REGIONS   /   DRAG TO PAINT",640,539,520,muted);
        g.setColour(Colour(0xff20192d));
        g.fillRoundedRectangle(40,594,1120,96,14);
        label(names[brush],55,625,220,colour(brush),22);
        label(brush==0?"DRY / WET     SIZE     DECAY     PRE-DELAY     HPF     LPF":"CLEAN / DARK     PITCH     FORMANT     DRIVE     DEPTH     MIX",290,625,600,muted);
        label("DSP PENDING",910,625,220,muted,12);
    }
    void mouseDown(const MouseEvent& e) override {
        auto p=local(e);
        if(p.y>=15 && p.y<65) {
            if(p.x>=1000 && p.x<=1160) layers=!layers;
            else if(p.x>=910 && p.x<1000) session.matrix.redoLast();
            else if(p.x>=820 && p.x<910) session.matrix.undoLast();
        }
        for(int i:{0,3})
            if(Rectangle<float>(40.f+i*226,85,216,57).contains(p)) brush=i;
        if(area.contains(p) && session.matrix.length) anchor=cursor=sample(p.x);
        repaint();
    }
    void mouseDrag(const MouseEvent& e) override {
        if(anchor>=0) { cursor=sample(local(e).x); repaint(); }
    }
    void mouseUp(const MouseEvent& e) override {
        if(anchor<0) return;
        cursor=sample(local(e).x);
        session.matrix.paint(anchor,cursor,brush);
        anchor=-1;
        repaint();
    }
};

class Processor final : public AudioProcessor {
    Session session;
public:
    Processor():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true)
                                              .withOutput("Out",AudioChannelSet::stereo(),true)) {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet();
        return in==l.getMainOutputChannelSet() && (in==AudioChannelSet::mono() || in==AudioChannelSet::stereo());
    }
    const String getName() const override { return "DISSONANCE VOXPAINT"; }
    void prepareToPlay(double rate,int) override { session.playback.prepare(rate); }
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer&) override { session.playback.process(buffer); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override { return new Editor(*this,session); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int,const String&) override {}
    void getStateInformation(MemoryBlock&) override {}
    void setStateInformation(const void*,int) override {}
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new vox::Processor; }
