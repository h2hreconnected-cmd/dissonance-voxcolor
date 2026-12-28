#pragma once
#include "FXGuide.h"
namespace vox {
struct About final:juce::Component{
    Family& family;
    TextButton close{"CLOSE"},activate{"ACTIVATE"},contact{"SOUNDCLOUD"},copy{"COPY VERSION"};
    TextEditor key;
    Image cat=ImageFileFormat::loadFrom(AboutCat::png,sizeof(AboutCat::png));
    Image logo=ImageFileFormat::loadFrom(BinaryData::wordmark_png,BinaryData::wordmark_pngSize);
    String status;
    bool hover=false;
    About(Family& f):family(f){
        for(auto* b:{&activate,&close,&contact,&copy})addAndMakeVisible(b);
        addAndMakeVisible(key);key.setPasswordCharacter('*');key.setTextToShowWhenEmpty("DISSONANCE KEY",Colours::grey);
        close.onClick=[this]{if(family.activated)setVisible(false);};
        copy.onClick=[]{SystemClipboard::copyTextToClipboard("DISSONANCE VOXPAINT 0.5.0 / ALPHA 05");};
        contact.onClick=[]{URL("https://soundcloud.com/hollalottahash").launchInDefaultBrowser();};
        activate.onClick=[this]{
            if(family.activate(key.getText())){key.clear();status.clear();resized();}
            else status=family.activationError;
            repaint();
        };
        setWantsKeyboardFocus(true);
    }
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey&&family.activated){setVisible(false);return true;}return false;
    }
    void mouseMove(const MouseEvent& e) override{hover=e.y>=160&&e.y<340;repaint();}
    void resized()override{
        close.setBounds(748,103,84,30);close.setVisible(family.activated);
        key.setBounds(408,450,245,32);activate.setBounds(660,450,132,32);
        key.setVisible(!family.activated);activate.setVisible(!family.activated);
        copy.setBounds(408,531,188,32);contact.setBounds(604,531,188,32);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xdc090711));g.setColour(Colour(0xff121015));g.fillRoundedRectangle(350,80,500,520,20);
        g.drawImage(logo,Rectangle<float>(465,87,270,90));g.drawImage(cat,Rectangle<float>(491,165,218,173));
        g.setColour(Colour(0xffdcc0ff));g.setFont(18.f);
        g.drawText(hover?"Paint the silence.":"VOXPAINT   /   SPIZDIL EDITION",355,344,490,30,Justification::centred);
        g.setFont(14.f);g.drawText(String::fromUTF8(u8"Навайбкодил ровно за 2 часа."),355,370,490,23,Justification::centred);
        g.setFont(12.f);g.drawText("ALPHA 05     0.5.0     /     RAZNOGLASIJA",355,394,490,20,Justification::centred);
        g.drawText(family.activated?"DISSONANCE   /   ACTIVE":"Enter your DISSONANCE key",355,417,490,25,Justification::centred);
        g.drawText(status,355,488,490,24,Justification::centred);
    }
};
}
