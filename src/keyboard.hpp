#pragma once
#include <windows.h>
#include "menu.hpp"
namespace frontier {
struct Keyboard {
    bool last[7]{};
    bool focus=false;

    template<class ReadKey>
    Keys poll(bool active,ReadKey read) {
        if(!active){focus=false;return {};}
        // Both toggle keys represent one action. Releasing one while holding
        // the other must not trigger another edge.
        const bool current[]={read(VK_F8)||read(VK_INSERT),read(VK_BACK),read(VK_RETURN),
                              read(VK_DOWN),read(VK_UP),read(VK_LEFT),read(VK_RIGHT)};
        bool hit[7]{};
        for(int i=0;i<7;++i) {
            hit[i]=focus && current[i] && !last[i];
            last[i]=current[i];
        }
        focus=true;
        return {hit[0],hit[1],hit[2],hit[3],hit[4],hit[5],hit[6],last[2]};
    }
};
} // namespace frontier
