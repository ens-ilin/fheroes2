// GPL-2.0-or-later. Russian main-menu lettering, drawn on the user's own shield.
#pragma once
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <array>
#include "ui_language.h"

namespace WatchSign
{
    constexpr int W=81, H=113;
    struct Point { double x=0, y=0, radius=0; };
    using Mask = std::array<double,W*H>;
    inline bool enabled=false;

    // At fractional scales the bottom right corner of the High Scores sign
    // can cover the first row of the shield. Keep the same painter's order
    // on subsequent repaints without changing either button's hit area.
    inline void preserveForeground(fheroes2::Sprite & shield, const fheroes2::Sprite & front)
    {
        if(shield.singleLayer() || front.singleLayer()) return;
        const int x0=std::max(shield.x(),front.x()), x1=std::min(shield.x()+shield.width(),front.x()+front.width());
        const int y0=std::max(shield.y(),front.y()), y1=std::min(shield.y()+shield.height(),front.y()+front.height());
        for(int y=y0; y<y1; ++y) for(int x=x0; x<x1; ++x) {
            if(front.transform()[(y-front.y())*front.width()+x-front.x()]==0)
                shield.transform()[(y-shield.y())*shield.width()+x-shield.x()]=1;
        }
    }

    // Each row is a brush stroke. Interpolate the nib radius, including the tapered tips.
    inline bool loadMask(Mask & mask)
    {
        std::ifstream input("files/lang/ru-newgame.pen");
        std::string row;
        int segments=0;
        while (std::getline(input,row)) {
            if(row.empty() || row[0]=='#') continue;
            std::istringstream parser(row);
            Point a,b;
            if(!(parser>>a.x>>a.y>>a.radius)) return false;
            auto safe=[](const Point & v){return v.x>=9 && v.x<=71 && v.y>=26 && v.y<=77 && v.radius>0 && v.radius<=2.4;};
            if(!safe(a)) return false;
            while((parser>>std::ws) && !parser.eof()) {
                if(!(parser>>b.x>>b.y>>b.radius) || !safe(b) || ++segments>400) return false;
                const double dx=b.x-a.x,dy=b.y-a.y, len=dx*dx+dy*dy;
                if(len<0.0001) return false;
                for(int y=int(std::min(a.y,b.y))-3; y<=int(std::max(a.y,b.y))+3; ++y)
                    for(int x=int(std::min(a.x,b.x))-3; x<=int(std::max(a.x,b.x))+3; ++x) {
                        const double t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/len,0.,1.);
                        const double dist=std::hypot(x-a.x-t*dx,y-a.y-t*dy);
                        const double alpha=std::clamp(a.radius+(b.radius-a.radius)*t+0.52-dist,0.,1.);
                        mask[y*W+x]=std::max(mask[y*W+x],alpha);
                    }
                a=b;
            }
        }
        return segments>=25;
    }

    inline void localize(std::vector<fheroes2::Sprite> & sprites)
    {
        enabled=false;
        if(fheroes2::getCurrentLanguage()!=fheroes2::SupportedLanguage::Russian || sprites.size()<4) return;
        for(int i=1;i<=3;++i) {
            const auto & s=sprites[i];
            if(s.width()!=W || s.height()!=H || s.x()!=482 || s.y()!=176) return;
        }
        Mask mask{};
        if(!loadMask(mask)) return;
        enabled=true;
        auto & first=sprites[1];
        // The highlight only changes the lettering. The legacy frame also had
        // a stray color change one row above the painted field.
        sprites[2]=first;
        const auto * src=first.image();
        // Keep the rim, studs, hinge, stamped central band and the outer silhouette.
        // Refinish only the two painted areas. Stable low-frequency metal grain.
        for(int y=24;y<=80;++y) for(int x=7;x<=73;++x) {
            const int pos=y*W+x;
            const bool upper=y>=27 && y<=48 && x>=17 && x<=64;
            const bool lower=y>=53 && y<=77 && x>=11 && x<=69;
            const double ink=mask[pos];
            const bool shadow=mask[pos-W-1]>.32;
            if(!upper && !lower && ink<=0 && !shadow) continue;
            const unsigned noise=((x*2137u+y*4789u+x*y*45943u) ^ (x*361u+y*177u))%97;
            const int band=std::abs(x-39);
            int plate=src[pos];
            if(upper || lower) {
                if(band<=8) {
                    plate=std::array<int,10>{33,34,32,31,34,33,30,34,32,33}[noise%10];
                    if(band==8 && noise<39) plate=28;
                    if(band==7 && noise<54) plate=36;
                }
                else plate=std::array<int,12>{34,34,62,34,61,34,34,62,34,34,33,62}[noise%12];
            }
            if(shadow) plate=36;
            const int patina=static_cast<int>(noise%3)-1;
            const int light=mask[pos-W] < .4 ? 1:0;
            const int tone=std::clamp(static_cast<int>(std::lround(127.-8.7*ink))+patina-light,116,128);
            for(int state=0;state<3;++state) {
                int value=plate;
                if(ink>=.13) {
                    const int shine=int(3+6*ink)+light;
                    if(state==0) value=tone;
                    if(state==1) value=std::max(108,tone-shine);
                    if(state==2) value=std::min(130,tone+2);
                }
                sprites[1+state].image()[pos]=static_cast<uint8_t>(value);
            }
        }
    }
}
