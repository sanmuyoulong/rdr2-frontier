#pragma once
#include "menu.hpp"
namespace frontier::ui {
struct Color {int r,g,b,a=255;};
constexpr Color ink{21,26,24,246},slate{34,42,37,248},paper{246,236,209},gold{220,177,107},
    sage{167,199,165},dim{191,192,171},rust{132,54,34},black{0,0,0,102};
constexpr float left=.592f,width=.361f,top=.117f,pad=.018f;
inline void box(float x,float y,float w,float h,Color c) {
    n::DRAW_RECT(x+w*.5f,y+h*.5f,w,h,c.r,c.g,c.b,c.a,false,false);
}
inline void txt(float x,float y,const char* text,Color c=paper,float size=.355f) {
    const char* s=n::VAR_STRING(10,"LITERAL_STRING",text);
    if(!s)return;
    n::_BG_SET_TEXT_SCALE(size,size);
    n::_BG_SET_TEXT_COLOR(c.r,c.g,c.b,c.a);
    n::_BG_DISPLAY_TEXT(s,x,y);
}
inline void line(float dy,const char* s,Color c=dim,float scale=.326f) {
    txt(left+pad,top+dy,s,c,scale);
}
inline void frame(float h,const char* title,const char* sub) {
    box(left+.004f,top+.007f,width,h,black);
    box(left,top,width,h,ink);
    box(left,top,width,.096f,slate);
    box(left,top,width,.003f,gold);
    line(.014f,"FRONTIER     /     漫游手记",gold,.304f);
    line(.044f,title,paper,.443f);
    txt(left+width-.081f,top+.052f,sub,sage,.311f);
}
inline void row(float dy,const char* s,const char* rhs,bool active) {
    if(active) {
        box(left+.008f,top+dy,width-.016f,.044f,rust);
        box(left+.008f,top+dy,.0028f,.044f,gold);
    }
    line(dy+.005f,s,active?paper:dim,.355f);
    if(rhs)txt(left+.207f,top+dy+.006f,rhs,active?paper:gold,.329f);
}
inline void footer(float y,const char* s) {
    box(left+pad,top+y,width-2*pad,.0014f,{137,137,108,150});
    line(y+.010f,s,dim,.295f);
}
inline void label(Menu& m,int i,const char*& title,const char*& extra) {
    constexpr const char* homes[]={"挑选野马","东部传说背包","常规枪械","使用前须知"};
    constexpr const char* tags[]={"18 种毛色","7 个配方","12 款","存档保护"};
    extra=nullptr;
    switch(m.page) {
    case Page::Home:title=homes[i];extra=tags[i];break;
    case Page::Horses:title=horses[i].breed;extra=horses[i].coat;break;
    case Page::Bags:title=recipes[i].name;extra=i==6?"最终配方":"前置配方";break;
    case Page::Hides:title=animals[recipes[m.recipe].hides[i]].name;extra="猎物一只";break;
    case Page::Guns:title=weapons[i].name;extra=m.world.waitingForGun(i)?"待拾取":(weapons[i].early?"常规款":"需解锁");break;
    default:title="";break;
    }
}
inline void guide(){
    frame(.483f,"出发之前","故事模式");
    line(.116f,"先在新槽位手动存档，保留原通关档。",paper);
    line(.158f,"只在野外站定使用，远离任务和营地。");
    line(.200f,"菜单不会暂停游戏，遇险时请立刻关闭。");
    line(.242f,"驯马、剥皮和拾枪可能计入图鉴和挑战。",gold);
    line(.284f,"请检查效果，换槽保存后再读档核对。");
    line(.326f,"若有异常，请退出并读取使用前的手动档。");
    line(.368f,"装有模组期间切勿进入线上模式。",gold);
    footer(.425f,"Backspace  返回                 F8 / Ins  关闭");
}
inline void confirm(Menu& m,Time now) {
    const char *a,*b;label(m,m.cursor(),a,b);
    const auto k=m.chosen().type;
    frame(.427f,k==Kind::Horse?"确认生成野马":(k==Kind::Carcass?"确认放置猎物":"确认放置枪械"),
          k==Kind::Gun?"查库存":"可重复");
    row(.114f,a,b,true);
    if(k==Kind::Horse){
        line(.178f,"在周围 6 到 16 米内自动寻找安全空地。",paper);
        line(.218f,"若有临时马，请先入厩，以免驯服后丢失。");
    }else if(k==Kind::Carcass){
        line(.178f,"放置普通猎物尸体，需自行取皮捐赠。",paper);
        line(.218f,m.chosen().index==Squirrel?"松鼠请先拾起，再从背包分解。":"请检查星级，向皮尔逊捐赠完美皮。");
    }else{
        line(.178f,"地上放一把枪，靠近时可能会自动拾取。",paper);
        line(.218f,"若枪已放进武器箱，请取消以免重复。");
    }
    line(.259f,"可能计入图鉴或挑战，请确认新档已另存。",gold);
    const bool scanning=m.world.loading() && k==Kind::Horse && m.world.search.initialized;
    char scanText[96]{};
    if(scanning)std::snprintf(scanText,sizeof scanText,"寻找空地  %d / %d    退格取消",
                              m.world.search.tested,spots::Search::total);
    line(.312f,scanning?scanText:(m.world.loading()?"正在加载，可按退格键取消":
         (!m.released?"松开回车，再长按一秒":"长按 Enter 一秒确认")),paper,.354f);
    box(left+pad,top+.357f,width-pad*2,.004f,slate);
    float progress=m.heldSince?float(now-m.heldSince)/Menu::holdMs:0.f;
    if(scanning)progress=float(m.world.search.tested)/spots::Search::total;
    if(progress>0)box(left+pad,top+.357f,(width-pad*2)*(progress>1?1:progress),.004f,gold);
    footer(.375f,"Backspace  取消                 F8 / Ins  关闭");
}
inline void draw(Menu& m,Time now) {
    if(!m.open()){
        if(m.toast.msg && offline() && !n::IS_PAUSE_MENU_ACTIVE() && n::IS_SCREEN_FADED_IN() &&
           !n::GET_IS_LOADING_SCREEN_ACTIVE() && n::IS_GAMEPLAY_CAM_RENDERING()){
            const float height=m.toast.advice?.148f:(m.toast.detail?.107f:.066f);
            box(left,top,width,height,ink);
            box(left,top,.003f,height,m.toast.ok?sage:gold);
            line(.016f,m.toast.msg,m.toast.ok?sage:paper,.344f);
            if(m.toast.detail)line(.057f,m.toast.detail,m.toast.ok?dim:gold,.323f);
            if(m.toast.advice)line(.098f,m.toast.advice,dim,.317f);
        }
        return;
    }
    // Block only menu key actions for this frame. Movement and pause remain available.
    for(Hash input:{key("input_frontend_accept"),key("input_frontend_cancel"),
            key("input_frontend_rdown"),key("input_game_menu_accept"),key("input_game_menu_cancel"),
            key("input_frontend_up"),key("input_frontend_down"),key("input_frontend_left"),key("input_frontend_right")})
        n::DISABLE_CONTROL_ACTION(0,input,true);
    if(m.page==Page::Guide){guide();return;}
    if(m.confirm){confirm(m,now);return;}
    const int num=m.size(),sel=m.cursor(),rows=num<6?num:6;
    int first=(sel/6)*6;
    if(first+rows>num)first=num-rows;
    char page[24]{};
    std::snprintf(page,sizeof page,"%02d  /  %02d",sel+1,num);
    const char *title="",*hint="",*hint2="";
    switch(m.page){
        case Page::Home:
            title="荒野补给";hint="仅限故事模式，菜单不会暂停游戏。";
            hint2="先手动另存新档，再按回车选择。";break;
        case Page::Horses:
            title="挑选野马";hint="优先找前方空地，再检查两侧和身后。";
            hint2="不会替你上鞍、改归属或写入马厩。";break;
        case Page::Bags:
            title="皮尔逊的背包配方";hint=recipes[m.recipe].need;
            hint2="先购入制皮工具，再选配方领取猎物。";break;
        case Page::Hides:
            title=recipes[m.recipe].name;hint=recipes[m.recipe].need;
            hint2="每种需一张完美皮。按回车选择猎物。";break;
        case Page::Guns:
            title="常规枪械";hint=m.world.pickup?"请先拾取地上的枪或等它消失。":"未拾取的枪消失后可重新放置。";
            hint2="每次放置都检查解锁和持有情况。";break;
        default:return;
    }
    float y=.112f+rows*.048f;
    frame(y+.159f,title,page);
    for(int j=0;j<rows;++j){
        const char *a,*b;label(m,first+j,a,b);
        row(.110f+j*.048f,a,b,first+j==sel);
    }
    line(y+.013f,hint,gold,.325f);
    line(y+.052f,hint2);
    footer(y+.103f,num>6?"上下选择   左右翻页   回车确认   退格返回":"上下选择    回车确认    退格返回    F8 / Ins 关闭");
}
} // namespace frontier::ui
