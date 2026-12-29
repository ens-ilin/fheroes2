// GPL-2.0-or-later. Exercise the normal display, the game's hover frame and real Button press/release.
#pragma once
#include "image_tool.h"
#include <SDL_stdinc.h>
#include <fstream>
#include <algorithm>
namespace WatchSign
{
    inline void capture(fheroes2::Display & display, std::initializer_list<fheroes2::Button*> buttons)
    {
        const std::string dir="../Workshop/MenuRU/";
        std::ofstream log(dir+"capture.txt");
        log<<display.width()<<"x"<<display.height()<<std::endl;
        const bool ru=WatchSign::russian();
        if(!fheroes2::Save(display,dir+"0.png")) return;
        if(!ru) { log<<"PASS: original menu"<<std::endl; return; }
        const int zoom=display.width()==640?3:1;
        const int stride=buttons.begin()[0]->area().width*zoom+24;
        int height=0;
        for(auto * b:buttons) height+=b->area().height*zoom+10;
        fheroes2::Image sheet(stride*3,height);
        sheet.fill(34);
        const int sw=display.width(), sh=display.height();
        const std::vector<uint8_t> start(display.image(),display.image()+sw*sh);
        int row=5,idx=0;
        for(auto * button:buttons) {
            const int id=1+4*idx++;
            const auto area=button->area();
            log<<"button "<<id<<" "<<area.x<<" "<<area.y<<" "<<area.width<<" "<<area.height<<" ";
            const int tw=area.width*zoom, th=area.height*zoom;
            for(int i=0;i<3;++i) {
                const auto & frame=fheroes2::AGG::GetICN(ICN::BTNSHNGL,id+i);
                if(frame.x()!=area.x || frame.y()!=area.y || frame.width()!=area.width || frame.height()!=area.height) return;
                if(i==1) fheroes2::Blit(frame,display,frame.x(),frame.y());
                if(i==2) button->drawOnPress();
                fheroes2::Image region(area.width,area.height);
                fheroes2::Copy(display,area.x,area.y,region,0,0,area.width,area.height);
                fheroes2::Image scaled(tw,th);
                fheroes2::Resize(region,scaled);
                fheroes2::Copy(scaled,0,0,sheet,i*stride+(stride-tw)/2,row,tw,th);
                if(i==0) continue;
                int diff=0;
                for(int pos=0;pos<sw*sh;++pos) {
                    if(display.image()[pos]==start[pos]) continue;
                    const int x=pos%sw-area.x, y=pos/sw-area.y;
                    if(x<0 || y<0 || x>=area.width || y>=area.height) return;
                    ++diff;
                }
                log<<diff<<" ";
                if(diff==0) return;
                if(i==1) {
                    const auto & face=fheroes2::AGG::GetICN(ICN::BTNSHNGL,id);
                    fheroes2::Blit(face,display,face.x(),face.y());
                    if(!std::equal(start.begin(),start.end(),display.image())) {log<<"hover return error";return;}
                    fheroes2::Blit(frame,display,frame.x(),frame.y());
                }
            }
            button->drawOnRelease();
            if(!std::equal(start.begin(),start.end(),display.image())) {log<<"release error";return;}
            log<<"return 0"<<std::endl;
            row+=th+10;
        }
        if(!fheroes2::Save(sheet,dir+"states.png")) return;
        log<<"PASS: 5 signs, equal bounds, restored frames"<<std::endl;
    }
}
