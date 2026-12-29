// GPL-2.0-or-later. Indexed overlays in original UI coordinates.
#pragma once
#include <fstream>
#include <vector>
#include "ui_language.h"

namespace WatchSign
{
    inline bool russian() { return fheroes2::getCurrentLanguage()==fheroes2::SupportedLanguage::Russian; }
    inline std::vector<uint8_t> layer(const char * name, size_t count) {
        std::ifstream stream(std::string("files/lang/ru-")+name+".ink",std::ios::binary);
        std::vector<uint8_t> bytes(count);
        if(!stream.read(reinterpret_cast<char *>(bytes.data()),static_cast<std::streamsize>(count)) || stream.peek()!=std::char_traits<char>::eof()) return {};
        return bytes;
    }
    inline void title(fheroes2::Sprite & s) {
        if(!russian() || s.width()!=640 || s.height()!=480) return;
        const auto data=layer("title",260*120);
        if(data.empty()) return;
        for(int y=0;y<120;++y) for(int x=0;x<260;++x) {
            const uint8_t c=data[y*260+x];
            if(c) s.image()[y*640+100+x]=c;
        }
    }
    inline void boards(std::vector<fheroes2::Sprite> & sprites) {
        if(!russian() || sprites.size()<20) return;
        struct Sign { int base,x,y,w,h; const char *name; };
        for(const auto & r: {Sign{5,195,180,80,77,"load"},Sign{9,408,107,80,76,"scores"},
                             Sign{13,303,137,76,43,"credits"},Sign{17,0,425,86,44,"quit"}}) {
            auto & face=sprites[r.base];
            if(face.x()!=r.x || face.y()!=r.y || face.width()!=r.w || face.height()!=r.h) continue;
            const int count=r.w*r.h;
            const auto ink=layer(r.name,3*count);
            if(ink.empty()) continue;
            sprites[r.base+1]=face;
            sprites[r.base+2]=face;
            for(int state=0;state<3;++state) {
                auto & dest=sprites[r.base+state];
                for(int pos=0;pos<count;++pos) {
                    const auto pixel=ink[state*count+pos];
                    if(pixel && (dest.singleLayer() || dest.transform()[pos]==0)) dest.image()[pos]=pixel;
                }
            }
        }
    }
}
