#pragma once
#include "FXGuide.h"
namespace vox {
struct About final:juce::Component{
    Family& family;
    TextButton close{"CLOSE"},activate{"ACTIVATE"},contact{"SOUNDCLOUD"},copy{"COPY VERSION"};
    TextEditor key;
    Image cat=ImageFileFormat::loadFrom(AboutCat::png,sizeof(AboutCat::png));
    Image logo=ImageFileFormat::loadFrom(BinaryData::wordmark_png,BinaryData::wordmark_pngSize);
    Image face=ImageFileFormat::loadFrom(BinaryData::paint_png,BinaryData::paint_pngSize);
    Image horns=ImageFileFormat::loadFrom(BinaryData::horns_png,BinaryData::horns_pngSize);
    String status;
    int chosen=0,hover=-1;
    About(Family& f):family(f){
        for(auto* b:{&activate,&close,&contact,&copy})addAndMakeVisible(b);
        addAndMakeVisible(key);
        key.setPasswordCharacter('*');
        key.setTextToShowWhenEmpty("DISSONANCE KEY",Colour(0xffaba5ba));
        key.setColour(TextEditor::backgroundColourId,Colour(0xff101015));
        key.setColour(TextEditor::outlineColourId,Colour(0xff464453));
        key.setColour(TextEditor::focusedOutlineColourId,Colour(0xffc29bf9));
        close.setTooltip(String::fromUTF8(u8"Закрыть окно"));
        copy.setTooltip(String::fromUTF8(u8"Скопировать название и версию плагина"));
        contact.setTooltip(String::fromUTF8(u8"Открыть профиль автора в SoundCloud"));
        key.setTooltip(String::fromUTF8(u8"Введите ключ DISSONANCE"));
        activate.setTooltip(String::fromUTF8(u8"Проверить ключ и активировать плагин"));
        close.onClick=[this]{if(family.activated)setVisible(false);};
        copy.onClick=[this]{
            SystemClipboard::copyTextToClipboard("DISSONANCE VOXPAINT 0.5.0 / ALPHA 05");
            if(family.activated){status=String::fromUTF8(u8"Версия скопирована");repaint();}
        };
        contact.onClick=[]{URL("https://soundcloud.com/hollalottahash").launchInDefaultBrowser();};
        activate.onClick=[this]{
            if(family.activate(key.getText())){key.clear();status.clear();resized();}
            else status=family.activationError;
            repaint();
        };
        setWantsKeyboardFocus(true);
    }
    void openFor(int effect){
        chosen=effect;hover=-1;status.clear();
        setVisible(true);toFront(true);grabKeyboardFocus();repaint();
    }
    bool keyPressed(const KeyPress& k)override{
        if(k==KeyPress::escapeKey&&family.activated){setVisible(false);return true;}
        if(key.hasKeyboardFocus(true))return false;
        int step=k==KeyPress::leftKey?-1:k==KeyPress::rightKey?1:k==KeyPress::upKey?-4:k==KeyPress::downKey?4:0;
        if(!step)return false;
        chosen=(chosen+step+12)%12;hover=-1;repaint();return true;
    }
    static Rectangle<int> tile(int i){return {502+138*(i%4),165+114*(i/4),130,106};}
    int hit(juce::Point<int> pos)const{
        for(int i=0;i<12;i++)if(tile(i).contains(pos))return i;
        return -1;
    }
    void mouseMove(const MouseEvent& e)override{
        int next=hit(e.getPosition());
        if(next==hover)return;
        hover=next;setMouseCursor(hover>=0?MouseCursor::PointingHandCursor:MouseCursor::NormalCursor);repaint();
    }
    void mouseExit(const MouseEvent&)override{hover=-1;setMouseCursor(MouseCursor::NormalCursor);repaint();}
    void mouseDown(const MouseEvent& e)override{
        int id=hit(e.getPosition());
        if(id>=0){chosen=id;grabKeyboardFocus();repaint();}
    }
    void resized()override{
        close.setBounds(958,96,88,32);close.setVisible(family.activated);
        key.setBounds(150,522,266,36);activate.setBounds(426,522,116,36);
        key.setVisible(!family.activated);activate.setVisible(!family.activated);
        copy.setBounds(748,593,145,35);contact.setBounds(903,593,143,35);
    }
    void portrait(Graphics& g,int id,Rectangle<int> box){
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(box);
        g.addTransform(AffineTransform::scale(box.getWidth()/256.f,box.getHeight()/144.f)
                       .translated(float(box.getX()),float(box.getY())));
        g.setImageResamplingQuality(Graphics::lowResamplingQuality);
        auto ink=effectInk(id);
        auto block=[&](int x,int y,int w,int h,float opacity=1.f){
            g.setColour(ink.withAlpha(opacity));g.fillRect(x,y,w,h);
        };
        // Offset silhouettes sit behind the original sprite, never across its face.
        if(id==0||id==3||id==6){
            for(int i=2;i>=1;--i){
                g.setOpacity(.38f/i);
                g.drawImageAt(face,(id==0?-1:1)*i*20,id==3?-8*i:0);
            }
        }
        g.setOpacity(1.f);
        if(id==11)g.drawImageTransformed(face,AffineTransform::scale(-1.f,1.f).translated(256.f,0.f));
        else g.drawImageAt(id==1?horns:face,0,0);
        switch(id){
            case 0: for(int j=0;j<4;j++)block(24+j*8,54-j*9,5,16+j*6,.3f+.2f*j);break;
            case 1: for(int x:{40,208}){block(x,40,4,20);block(x-8,48,20,4);}break;
            case 2: for(int j=0;j<5;j++){block(26,35+j*13,14+(j%3)*8,6);block(94+j*11,29,6,9);}break;
            case 3: for(int j=0;j<3;j++){block(28+j*10,49-j*8,5,18+j*16);block(102+j*12,32,8,4);}break;
            case 4: for(int j=0;j<2;j++)for(int x=-3;x<=3;x++)block(126+x*6,7+j*13+std::abs(x)*4,6,5);break;
            case 5: for(int x:{100,133}){block(x,18,24,16);block(x+4,14,16,24);g.setColour(Colours::black);g.fillRect(x+8,22,8,8);}break;
            case 6: block(103,21,6,17);block(116,21,6,17);break;
            case 7: block(71,29,7,48);block(77,20,8,12);block(67,61,19,32);block(71,93,13,6);block(84,99,19,5);break;
            case 8: for(int j=0;j<6;j++)block(88+j*11,39-j*5,10,5);block(139,14,5,16);block(128,14,16,5);break;
            case 9: for(int x:{45,123,205})for(int j=-2;j<=2;j++){int y=x==123?23:55;block(x+j*5,y,5,5);block(x,y+j*5,5,5);block(x+j*4,y+j*4,4,4);block(x-j*4,y+j*4,4,4);}break;
            case 10: for(int j=0;j<13;j++)block(90+j*6,23+roundToInt(8*std::sin(j*.8)),6,6);break;
            case 11: for(int j=0;j<2;j++)for(int y=-3;y<=3;y++)block(109+j*22+std::abs(y)*5,24+y*4,6,5);break;
        }
    }
    void paint(Graphics& g)override{
        int id=hover>=0?hover:chosen;
        auto ink=effectInk(id),white=Colour(0xfff1eef8),soft=Colour(0xffb1acbf);
        auto label=[&](String s,int x,int y,int w,int h,float size,Colour colour,int align=Justification::centredLeft){
            g.setFont(size);g.setColour(colour);g.drawFittedText(s,x,y,w,h,Justification(align),1);
        };
        g.fillAll(Colour(0xeb07070b));
        g.setColour(Colour(0xff131318));g.fillRoundedRectangle(110,62,980,596,20);
        g.setColour(Colour(0xff393841));g.drawRoundedRectangle(110,62,980,596,20,1);
        g.drawImage(logo,Rectangle<float>(143,79,202,67));
        label("VOXPAINT",364,89,160,29,24,white);
        label("SPIZDIL EDITION",365,117,166,17,12,soft);
        label("ALPHA 05   /   0.5.0",722,94,215,34,15,ink,Justification::centredRight);
        g.setColour(Colour(0xff35343d));g.drawHorizontalLine(148,150,1046);g.drawHorizontalLine(577,150,1046);
        Rectangle<float> stage(150,165,334,334);
        g.setGradientFill(ColourGradient(ink.withMultipliedBrightness(.32f),317,285,Colour(0xff0c0c10),317,480,true));
        g.fillRoundedRectangle(stage,13);
        label("ACTIVE FX",169,177,150,22,13,ink);
        label(String(id+1).paddedLeft('0',2)+" / 12",380,177,86,22,13,soft,Justification::centredRight);
        portrait(g,id,{157,206,320,180});
        label(effectTitle(id),165,395,304,33,26,ink,Justification::centred);
        g.setFont(15.f);g.setColour(white);
        g.drawFittedText(effectDescription(id),174,431,286,48,Justification::centred,2);
        for(int i=0;i<12;i++){
            auto rect=tile(i);auto colour=effectInk(i);
            g.setColour(i==id?colour.withMultipliedBrightness(.28f):Colour(0xff202026));
            g.fillRoundedRectangle(rect.toFloat(),9);
            if(i==id){g.setColour(colour);g.drawRoundedRectangle(rect.toFloat().reduced(.75f),9,1.5f);}
            portrait(g,i,{rect.getX()+1,rect.getY()+5,128,72});
            label(effectTitle(i),rect.getX(),rect.getY()+78,130,21,13,colour,Justification::centred);
        }
        if(family.activated){
            g.setColour(Colour(0xff75decf));g.fillEllipse(151,536,8,8);
            label("DISSONANCE   /   ACTIVE",171,523,236,34,14,white);
        }
        label(status.isEmpty()?String::fromUTF8(u8"Выбор персонажа не меняет звук."):status,
              550,515,495,50,15,!status.isEmpty()&&!family.activated?Colour(0xffff7587):soft,Justification::centredRight);
        g.drawImage(cat,Rectangle<float>(148,585,63,50));
        label("RAZNOGLASIJA",223,588,280,22,14,white);
        label(String::fromUTF8(u8"Навайбкодил ровно за 2 часа."),223,610,440,20,14,soft);
    }
};
}
