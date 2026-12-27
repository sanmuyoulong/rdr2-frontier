#pragma once
#include "hook.hpp"
#include <cstddef>
namespace frontier {
template<class T, std::size_t N> constexpr int countOf(const T(&)[N]) { return int(N); }
// RAGE model and item identifiers. All names here are canonical, lower-case ASCII.
constexpr Hash key(const char* s) {
    Hash h=0;
    for(;*s;++s) { h+=static_cast<unsigned char>(*s); h+=h<<10; h^=h>>6; }
    h+=h<<3; h^=h>>11; h+=h<<15;
    return h;
}
static_assert(key("hnt1")==0x38E0C39B && key("player_zero")==0x0D7114C9);
struct Horse { const char *breed, *coat, *model; };
inline constexpr Horse horses[]={
    {"阿拉伯马","白色","a_c_horse_arabian_white"},
    {"阿拉伯马","红栗色","a_c_horse_arabian_redchestnut_pc"},
    {"阿拉伯马","扭曲斑纹","a_c_horse_arabian_warpedbrindle_pc"},
    {"安达卢西亚马","浅粉色","a_c_horse_andalusian_perlino"},
    {"阿帕卢萨马","毯斑","a_c_horse_appaloosa_blanket"},
    {"阿帕卢萨马","豹纹毯斑","a_c_horse_appaloosa_leopardblanket"},
    {"阿帕卢萨马","斑点白","a_c_horse_appaloosa_fewspotted_pc"},
    {"美洲野马","格鲁洛暗褐色","a_c_horse_mustang_grullodun"},
    {"美洲野马","自然骝色","a_c_horse_mustang_wildbay"},
    {"纯血马","血骝色","a_c_horse_thoroughbred_bloodbay"},
    {"纯血马","灰色斑纹","a_c_horse_thoroughbred_dapplegrey"},
    {"美国标准种马","黑色","a_c_horse_americanstandardbred_black"},
    {"美国标准种马","鹿皮棕色","a_c_horse_americanstandardbred_buckskin"},
    {"北达科他马","蓝沙色","a_c_horse_nokota_blueroan"},
    {"北达科他马","白沙色","a_c_horse_nokota_whiteroan"},
    {"美国花马","托比亚诺","a_c_horse_americanpaint_tobiano"},
    {"美国花马","欧维欧","a_c_horse_americanpaint_overo"},
    {"匈牙利混种马","浅栗色","a_c_horse_hungarianhalfbred_flaxenchestnut"}
};
struct Animal { const char *name,*model; Hash outfit; };
enum AnimalID { Deer,Buck,Elk,Badger,Squirrel,Panther,Bison,Raccoon,Boar,Iguana,Beaver,Rabbit,Cougar,Wolf };
inline constexpr Animal animals[]={
    {"鹿","a_c_deer_01",0x6FCE82B3},
    {"公鹿","a_c_buck_01",0x59A22560},
    {"麋鹿","a_c_elk_01",0xFF9B2775},
    {"獾","a_c_badger_01",0x623B894E},
    {"松鼠","a_c_squirrel_01",0x2EE73029},
    {"山狮","a_c_panther_01",0xF2EB40BD},
    {"野牛","a_c_buffalo_01",0xBA56B4B8},
    {"浣熊","a_c_raccoon_01",0x739A5D57},
    {"野猪","a_c_boar_01",0x59FB12D0},
    {"鬣蜥","a_c_iguana_01",0},
    {"河狸","a_c_beaver_01",0x85FF21BA},
    {"兔","a_c_rabbit_01",0x527892CC},
    {"美洲狮","a_c_cougar_01",0xEEE1D38F},
    {"狼","a_c_wolf",0xC2066266}
};
struct Recipe { const char *name, *need; AnimalID hides[3]; };
inline constexpr Recipe recipes[]={
    {"补剂背包","把营地药品车升级两次",{Deer,Buck,Elk}},
    {"原料背包","向皮尔逊捐赠五具动物尸体",{Deer,Badger,Squirrel}},
    {"工具背包","向营地捐赠三件贵重物品",{Deer,Elk,Panther}},
    {"补给品背包","把营地补给车升级两次",{Deer,Bison,Raccoon}},
    {"材料背包","在岗哨营火制作三次",{Deer,Boar,Iguana}},
    {"贵重物背包","向营地捐款 50 美元",{Deer,Beaver,Rabbit}},
    {"东部传说背包","请先在皮尔逊处制作前六种背包",{Deer,Cougar,Wolf}}
};
struct Weapon { const char *name,*code; bool early; };
// First three are store stock by the time HNT1 has been completed.
// Later stock always needs a positive unlock result.
inline constexpr Weapon weapons[]={
    {"捕猎步枪","weapon_rifle_varmint",true},
    {"春田步枪","weapon_rifle_springfield",true},
    {"火山手枪","weapon_pistol_volcanic",true},
    {"斯科菲尔德左轮手枪","weapon_revolver_schofield",false},
    {"双动式左轮手枪","weapon_revolver_doubleaction",false},
    {"勒马特左轮手枪","weapon_revolver_lemat",false},
    {"M1899 手枪","weapon_pistol_m1899",false},
    {"半自动手枪","weapon_pistol_semiauto",false},
    {"毛瑟手枪","weapon_pistol_mauser",false},
    {"埃文斯连发步枪","weapon_repeater_evans",false},
    {"泵动式霰弹枪","weapon_shotgun_pump",false},
    {"半自动霰弹枪","weapon_shotgun_semiauto",false}
};
enum class Kind { Horse,Carcass,Gun };
struct Request { Kind type; int index; };
constexpr bool valid(Request q) {
    if(q.index<0) return false;
    switch(q.type){
        case Kind::Horse: return q.index<countOf(horses);
        case Kind::Carcass: return q.index<countOf(animals);
        case Kind::Gun: return q.index<countOf(weapons);
    }
    return false;
}
} // namespace frontier
