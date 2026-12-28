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
    constexpr const char* homes[]={"挑选野马","东部传说背包","常规枪械","时间与天气","探索手册","使用前须知"};
    constexpr const char* tags[]={"18 种毛色","7 个配方","12 款","原版","24 条线索","存档保护"};
    static_assert(countOf(homes)==countOf(destinations) && countOf(tags)==countOf(homes));
    constexpr const char* progress[]={"0 / 6","1 / 6","2 / 6","3 / 6","4 / 6","5 / 6","6 / 6"};
    extra=nullptr;
    switch(m.page) {
    case Page::Home:title=homes[i];extra=i==3 && m.scenery.active()?"生效中":tags[i];break;
    case Page::Horses:title=horses[i].breed;extra=horses[i].coat;break;
    case Page::Bags:title=recipes[i].name;extra=i==6?"最终配方":"前置配方";break;
    case Page::Hides:title=animals[recipes[m.recipe].hides[i]].name;extra="猎物一只";break;
    case Page::Guns:title=weapons[i].name;extra=m.world.waitingForGun(i)?"待拾取":(weapons[i].early?"常规款":"需解锁");break;
    case Page::Ambience:
        if(i==0){title="时间流速";extra=rates[m.scenery.rate].name;}
        if(i==1){title="临时天气";extra=skies[m.scenery.sky].name;}
        if(i==2){title="全部停用";extra=m.scenery.active()?"立即停止":"已停用";}
        break;
    case Page::Clock:title=rates[i].name;extra=i==m.scenery.rate?"当前":(i?"减速":"停止减速");break;
    case Page::Weather:title=skies[i].name;extra=i==m.scenery.sky?"当前":(i?"五分钟":"停止干预");break;
    case Page::Sections:
        title=sections[i];
        extra=m.journal.ready?progress[m.journal.count(i*perSection,perSection)]:"只读";
        break;
    case Page::Trails:{
        const int id=m.section*perSection+i;
        title=trails[id].title;extra=m.journal.visited(id)?"已探索":"待探索";break;
    }
    default:title="";break;
    }
}
inline void entry(const Menu& m) {
    const auto& t=trails[m.trailId()];
    const bool checked=m.journal.visited(m.trailId());
    frame(.527f,t.title,checked?"已探索":"待探索");
    line(.113f,"壹    线索",gold,.295f);
    line(.149f,t.clue,paper,.335f);
    line(.206f,"贰    地区",m.depth?gold:dim,.295f);
    line(.242f,m.depth?t.region:"按右方向键展开地区",m.depth?paper:dim);
    line(.299f,"叁    寻访方法",m.depth==2?gold:dim,.295f);
    if(m.depth==2){
        line(.335f,t.where,paper,.318f);
        line(.373f,t.tip,paper,.318f);
    }else line(.335f,m.depth?"再按右方向键展开详情":"尚未展开",dim);
    line(.424f,!m.journal.ready?"手册为只读，无法保存勾选。":
         (m.noteFailed?"写入本机手册失败，原记录未变。":
         (checked?"回车取消勾选，仅影响本机手册。":"回车标记为已探索，仅记录在本机。")),sage,.306f);
    footer(.470f,"左收起    右展开    回车勾选    退格返回");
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
    const bool clock=m.page==Page::Clock;
    frame(.427f,m.changingScene()?(clock?"确认时钟减速":"确认临时天气"):
          (k==Kind::Horse?"确认生成野马":(k==Kind::Carcass?"确认放置猎物":"确认放置枪械")),
          m.changingScene()?"仅本次":(k==Kind::Gun?"查库存":"可重复"));
    row(.114f,a,b,true);
    if(m.changingScene()){
        line(.178f,clock?"只减慢日夜流逝，角色照常行动。":"临时覆盖五分钟，到时交还游戏。",paper);
        line(.218f,"任务、过场、存档或切出游戏时停用。");
    }else if(k==Kind::Horse){
        line(.178f,"在周围 6 到 16 米内自动寻找安全空地。",paper);
        line(.218f,"若有临时马，请先入厩，以免驯服后丢失。");
    }else if(k==Kind::Carcass){
        line(.178f,"放置普通猎物尸体，需自行取皮捐赠。",paper);
        line(.218f,m.chosen().index==Squirrel?"松鼠请先拾起，再从背包分解。":"请检查星级，向皮尔逊捐赠完美皮。");
    }else{
        line(.178f,"地上放一把枪，靠近时可能会自动拾取。",paper);
        line(.218f,"若枪已放进武器箱，请取消以免重复。");
    }
    line(.259f,m.changingScene()?"可能影响遭遇时机，接任务前请全部停用。":
         "可能计入图鉴或挑战，请确认新档已另存。",gold);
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
    if(m.page==Page::Entry){entry(m);return;}
    if(m.confirm){confirm(m,now);return;}
    const int num=m.size(),sel=m.cursor(),rows=num<6?num:6;
    int first=(sel/6)*6;
    if(first+rows>num)first=num-rows;
    char page[24]{};
    std::snprintf(page,sizeof page,"%02d  /  %02d",sel+1,num);
    const char *title="",*hint="",*hint2="";
    char status[96]{};
    switch(m.page){
        case Page::Home:
            title="自由漫游";hint="仅限故事模式，菜单不会暂停游戏。";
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
        case Page::Ambience:
        case Page::Clock:
        case Page::Weather:{
            const int sec=m.scenery.remaining(now);
            if(sec)std::snprintf(status,sizeof status,"临时天气    %s    剩余 %d 分 %02d 秒",
                                skies[m.scenery.sky].name,sec/60,sec%60);
            title=m.page==Page::Clock?"时间流速":(m.page==Page::Weather?"临时天气":"时间与天气");
            hint=sec?status:(m.page==Page::Clock?"只减慢时钟，倍率为近似值。":"天气最长五分钟，时间只减速。");
            hint2="Ctrl + F8 立即停用，骑马时也可使用。";break;
        }
        case Page::Sections:
            title="探索手册";
            std::snprintf(status,sizeof status,"本机已探索    %d / %d    各存档共用",m.journal.count(),countOf(trails));
            hint=m.journal.ready?status:"本机记录不可用，仍可阅读线索。";
            hint2="手动勾选，不读取或改变任务进度。";break;
        case Page::Trails:
            title=sections[m.section];hint="回车读线索，按右方向键逐级展开。";
            hint2="寻访奇遇前，建议停用时间和天气效果。";break;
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
