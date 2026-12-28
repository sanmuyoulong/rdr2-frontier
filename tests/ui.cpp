// Simulated game frames and keyboard edges, using the production menu and draw code.
#define FRONTIER_UI_TEST
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "world.cpp"
#include "draw.hpp"
#include "keyboard.hpp"
#include <set>
namespace {
Keys toggle{true},backKey{false,true},accept{false,false,true,false,false,false,false,true},
     hold{false,false,false,false,false,false,false,true},nextKey{false,false,false,true};
Menu startAt(int category) {
    reset();
    Menu m{};
    m.advance(toggle,10,true);
    CHECK(m.page==Page::Home);
    for(int i=0;i<category;++i)m.advance(nextKey,11+i,true);
    m.advance(accept,40,true);
    CHECK(m.page!=Page::Home);
    return m;
}
void shortcuts(){
    reset();
    Menu m{};
    Keyboard kb{};
    Time now=100;
    auto step=[&](std::set<int> keys,bool focused=true){
        auto input=kb.poll(focused,[&](int vk){
            CHECK(vk!=VK_F6);
            return keys.count(vk)>0;
        });
        m.advance(input,now+=20,focused);
    };
    step({});step({VK_F6});step({});CHECK(!m.open());
    for(int keyCode:{VK_F8,VK_INSERT}){
        step({keyCode});CHECK(m.open());
        step({keyCode});step({VK_F8,VK_INSERT});step({VK_INSERT});CHECK(m.open());
        step({});step({VK_F6});CHECK(m.open() && m.page==Page::Home);
        step({});step({keyCode});CHECK(!m.open());step({});
        step({keyCode},false);step({keyCode});CHECK(!m.open());step({});
    }
    step({VK_F8});step({});step({VK_RETURN});step({});step({VK_RETURN});
    CHECK(m.confirm);step({});step({VK_INSERT});CHECK(!m.open() && !m.confirm);
    noSpawn();
    std::puts("PASS: F8 and Insert toggle, photo key ignored, focus and held-key guards, cancellation");
}
void menus(){
    auto m=startAt(0);
    m.advance(accept,50,true);
    CHECK(m.confirm);
    m.advance(hold,1300,true);
    noSpawn(); CHECK(!m.world.loading());
    m.advance({},1320,true);m.advance(hold,1350,true);m.advance(hold,2349,true);
    noSpawn(); CHECK(!m.world.loading());
    m.advance({},2350,true);m.advance(hold,2400,true);m.advance(hold,3400,true);
    CHECK(m.world.loading() && !calls(n::CREATE_PED));
    m.advance(hold,3450,true);
    CHECK(!m.open() && m.toast.ok && calls(n::CREATE_PED)==1);
    for(int i=0;i<200;++i)m.advance(hold,3500+i*15,true);
    CHECK(!m.open() && calls(n::CREATE_PED)==1);
    for(int i=0;i<6;++i) {
        m=startAt(1);
        m.advance(accept,50,true);
        CHECK(m.page==Page::Hides);
        m.advance(accept,60,true);m.advance({},70,true);m.advance(hold,80,true);m.advance(hold,1080,true);
        CHECK(m.world.loading());
        if(i==0)m.advance(toggle,1100,true);
        if(i==1)m.advance(backKey,1100,true);
        if(i==2)m.advance({},1100,false);
        if(i==3){set(n::GET_MISSION_FLAG,1);m.advance({},1100,true);}
        if(i==4){set(n::NETWORK_IS_IN_SESSION,1);m.advance({},1100,true);}
        if(i==5){set(n::SAVEGAME_IS_SAVE_PENDING,1);m.advance({},1100,true);}
        CHECK(!m.world.loading() && !m.confirm);
        CHECK(calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==int(i!=4));noSpawn();
    }
    m=startAt(2);
    m.advance(accept,50,true);m.advance({},60,true);m.advance(hold,70,true);
    m.advance(hold,1070,true);m.advance(hold,1170,true);
    CHECK(m.toast.ok && !m.open() && calls(n::CREATE_PICKUP)==1);
    m=startAt(5); CHECK(m.page==Page::Guide);
    m.advance(accept,50,true);CHECK(!m.confirm);
    m.advance(backKey,60,true); CHECK(m.page==Page::Home);
    m.advance({},30061,true);CHECK(!m.open());noSpawn();
    for(int c=0;c<3;++c) {
        m=startAt(c);
        const int len=m.size();
        for(int i=0;i<len;++i) {
            CHECK(m.cursor()==i);
            m.advance(accept,100+i*20,true);
            const int variants=c==1?3:1;
            for(int v=0;v<variants;++v) {
                if(c==1)m.advance(accept,101+i*20+v*3,true);
                CHECK(m.confirm && valid(m.chosen()));
                CHECK(m.chosen().index==(c==1?int(recipes[i].hides[v]):i));
                m.advance(backKey,102+i*20+v*3,true);
                if(c==1)m.advance(nextKey,103+i*20+v*3,true);
            }
            if(c==1)m.advance(backKey,112+i*20,true);
            m.advance(nextKey,113+i*20,true);
        }
        CHECK(m.cursor()==0);noSpawn();
    }
}
void repeatMenu(){
    auto confirmAgain=[](Menu& m,Time now){
        m.advance(accept,now,true);CHECK(m.confirm);
        m.advance({},now+20,true);m.advance(hold,now+40,true);
        m.advance(hold,now+1040,true);m.advance(hold,now+1060,true);
        CHECK(!m.open());
    };
    for(int cat:{0,1}){
        auto m=startAt(cat);
        if(cat==1)m.advance(accept,55,true);
        const auto first=m.chosen();
        confirmAgain(m,100);
        CHECK(m.toast.ok && calls(n::CREATE_PED)==1);
        m.advance(hold,1200,true);CHECK(!m.open() && calls(n::CREATE_PED)==1);
        m.advance(toggle,1210,true);m.advance(accept,1230,true);
        if(cat==1)m.advance(accept,1250,true);
        CHECK(m.chosen().index==first.index && m.chosen().type==first.type);
        confirmAgain(m,1270);
        CHECK(m.toast.ok && calls(n::CREATE_PED)==2 && !calls(n::DELETE_PED));
    }
    auto m=startAt(2);
    confirmAgain(m,100);
    CHECK(m.toast.ok && calls(n::CREATE_PICKUP)==1 && m.world.waitingForGun(0));
    const char *title,*extra;
    m.advance(toggle,1200,true);m.advance(accept,1210,true);
    ui::label(m,0,title,extra);CHECK(std::string(extra)=="待拾取");
    set(n::DOES_PICKUP_EXIST,0);
    m.advance({},1220,true);ui::label(m,0,title,extra);
    CHECK(std::string(extra)!="待拾取" && !m.world.waitingForGun(0));
    set(n::DOES_PICKUP_EXIST,1);
    confirmAgain(m,1250);
    CHECK(m.toast.ok && calls(n::CREATE_PICKUP)==2);
    set(n::HAS_PICKUP_BEEN_COLLECTED,1);set(n::HAS_PED_GOT_WEAPON,1);
    m.advance(toggle,2350,true);m.advance(accept,2360,true);confirmAgain(m,2400);
    CHECK(!m.toast.ok && calls(n::CREATE_PICKUP)==2);
    std::puts("PASS: confirmed repeats, no auto-repeat, pickup state cleared, ownership rechecked");
}
void horseMenu(){
    for(int i=0;i<4;++i){
        auto m=startAt(0);
        m.advance(accept,50,true);m.advance({},60,true);m.advance(hold,70,true);
        m.advance(hold,1070,true);
        CHECK(m.world.loading());
        set(n::IS_POINT_ON_ROAD,1);
        m.advance({},1080,true);
        CHECK(m.world.search.tested==4 && m.world.loading());
        if(i==0){
            m.advance(backKey,1090,true);CHECK(!m.world.loading() && !m.confirm);
            noSpawn();
        }else if(i==1){
            set(n::SAVEGAME_IS_SAVE_PENDING,1);
            m.advance({},1090,true);
            CHECK(!m.open() && m.toast.msg && std::strstr(m.toast.msg,"保存"));noSpawn();
        }else if(i==2){
            for(int frame=0;frame<15;++frame)m.advance({},1100+16*frame,true);
            CHECK(!m.open() && !m.world.loading() && m.toast.advice && std::strstr(m.toast.detail,"道路 64"));
            m.advance({},9000,true);CHECK(m.toast.msg && !m.toast.ok);
            m.advance({},10000,true);CHECK(!m.toast.msg);noSpawn();
        }else{
            on(n::IS_POINT_ON_ROAD,[]{reply(int(std::fabs(arg<float>(0)-origin.x)>.1f ||
                std::fabs(arg<float>(1)-origin.y+10.f)>.1f));});
            for(int frame=0;frame<16;++frame)m.advance({},1100+16*frame,true);
            CHECK(!m.open() && m.toast.ok && std::strstr(m.toast.msg,"正后方"));
            CHECK(calls(n::CREATE_PED)==1);
        }
    }
}
void drawCommands(){
    reset();
    FILE* file=std::fopen("build/frames.tsv","wb");
    CHECK(file);
    int frame=0;
    float size=0;
    int r=0,g=0,b=0,a=0;
    on(n::DISABLE_CONTROL_ACTION,[]{CHECK(arg<int>(0)==0 && arg<int>(2)==1);});
    on(n::DRAW_RECT,[&]{
        float w=arg<float>(2),h=arg<float>(3),x=arg<float>(0)-w/2,y=arg<float>(1)-h/2;
        CHECK(w>0 && h>0 && x>=0 && y>=0 && x+w<1 && y+h<1);
        std::fprintf(file,"%d\tbox\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%d\t%d\t%d\t-\n",
            frame,x,y,w,h,arg<int>(4),arg<int>(5),arg<int>(6),arg<int>(7));
    });
    on(n::VAR_STRING,[]{
        CHECK(arg<int>(0)==10 && std::string(arg<const char*>(1))=="LITERAL_STRING");
        reply(arg<const char*>(2));
    });
    on(n::_BG_SET_TEXT_SCALE,[&]{size=arg<float>(1);});
    on(n::_BG_SET_TEXT_COLOR,[&]{r=arg<int>(0);g=arg<int>(1);b=arg<int>(2);a=arg<int>(3);});
    on(n::_BG_DISPLAY_TEXT,[&]{
        auto s=arg<const char*>(0);CHECK(s && std::strlen(s)<100 && *s && size>0);
        CHECK(!std::strstr(s,"仅一次") && !std::strstr(s,"本次已放置"));
        std::fprintf(file,"%d\ttext\t%.6f\t%.6f\t%.6f\t0\t%d\t%d\t%d\t%d\t%s\n",
            frame,arg<float>(1),arg<float>(2),size,r,g,b,a,s);
    });
    auto snap=[&](Menu& m){++frame;ui::draw(m,1500);};
    Menu m;
    m.journal.ready=true;
    for(Page p:{Page::Home,Page::Ambience,Page::Clock,Page::Weather,Page::Sections,Page::Trails,Page::Entry,Page::Horses,Page::Bags}){
        m.page=p;
        if(p==Page::Ambience){m.scenery.rate=2;m.scenery.sky=7;m.scenery.expires=266500;}
        if(p==Page::Entry)m.depth=1;
        snap(m);
    }
    m.page=Page::Guide;snap(m);
    for(Page p:{Page::Horses,Page::Hides,Page::Guns,Page::Weather,Page::Clock}){
        m.page=p;m.confirm=true;m.heldSince=1000;m.released=true;snap(m);
        m.resetConfirm();
    }
    for(Page p:{Page::Home,Page::Horses,Page::Bags,Page::Hides,Page::Guns,Page::Ambience,Page::Clock,Page::Weather,Page::Sections}){
        m.page=p;
        for(int i=0;i<m.size();i++){m.cursor()=i;snap(m);}
    }
    for(int i=0;i<countOf(trails);++i){
        m.section=i/perSection;m.trail=i%perSection;
        m.page=Page::Trails;snap(m);
        m.page=Page::Entry;
        for(m.depth=0;m.depth<3;++m.depth)snap(m);
        m.journal.bits|=1u<<i;snap(m);
    }
    m.page=Page::Sections;snap(m);
    m.page=Page::Entry;m.noteFailed=true;m.depth=2;snap(m);
    m.journal.ready=false;snap(m);
    m={};m.page=Page::Horses;m.confirm=true;
    m.world.load.ped=player;m.world.load.req=horse;
    m.world.search.initialized=true;m.world.search.tested=32;snap(m);
    m={};
    auto& s=m.world.search;
    s.tested=64;s.rejected[spots::NoGround]=30;s.rejected[spots::Height]=19;s.rejected[spots::Road]=15;
    m.toast=s.failure();snap(m);
    for(int i=1;i<spots::Count;++i){
        s={};s.tested=64;s.rejected[i]=64;
        m.toast=s.failure();snap(m);
    }
    s={};Vec3 position{};
    m.toast=s.step(player,position);CHECK(m.toast.ok);snap(m);
    std::fclose(file);
    std::printf("PASS: menu routes, hold, cancellation, %d mock draw frames\n",frame);
}
}
int main(){shortcuts();menus();repeatMenu();horseMenu();drawCommands();}
