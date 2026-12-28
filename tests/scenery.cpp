// Production menu + mocked native ABI. The checklist uses only a new test directory.
#define FRONTIER_UI_TEST
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "world.cpp"
#include "menu.hpp"
#include <filesystem>
namespace {
Hash forced=0,secondary=0,weather=0;
bool reflected=false;
const std::vector<Gate> extraGates={
    block(n::GET_RANDOM_EVENT_FLAG),block(n::IS_MINIGAME_IN_PROGRESS),
    block(n::IS_PLAYER_TELEPORT_ACTIVE),block(n::IS_SCREEN_FADING_IN),block(n::IS_SCREEN_FADING_OUT)
};
void setup(){
    reset();forced=secondary=weather=0;reflected=false;
    for(auto g:extraGates)deny({g.id,0});
    on(n::_GET_FORCED_WEATHER,[]{
        *arg<Hash*>(0)=forced?forced:(reflected?weather:0);
        *arg<Hash*>(1)=secondary;
    });
    on(n::_SET_OVERRIDE_WEATHER,[]{
        CHECK(!forced && !secondary && !weather);
        weather=arg<Hash>(0);CHECK(weather);
    });
    on(n::CLEAR_OVERRIDE_WEATHER,[]{ CHECK(weather && !forced && !secondary); weather=0; });
    on(n::_PAUSE_CLOCK_THIS_FRAME,[]{CHECK(arg<int>(0)==1);});
}
void both(Scenery& s){
    CHECK(s.apply(true,2,player,10).ok && s.apply(false,1,player,20).ok);
    CHECK(s.active() && s.remaining(20)==300 && weather==key("sunny"));
}
void clockOnly(){
    for(int i=0;i<countOf(rates);++i){
        setup();
        Scenery s;
        CHECK(s.apply(true,i,player,0).ok);
        for(int j=1;j<=100;++j)CHECK(!s.tick(j*16,true).msg);
        CHECK(calls(n::_PAUSE_CLOCK_THIS_FRAME)==100-rates[i].percent);
        CHECK(!calls(n::_SET_OVERRIDE_WEATHER) && !calls(n::CLEAR_OVERRIDE_WEATHER));
        CHECK(s.apply(true,0,player,1601).ok && !s.active());
        s.tick(1700,true);
        CHECK(calls(n::_PAUSE_CLOCK_THIS_FRAME)==100-rates[i].percent);
        noSpawn();
    }
}
void weatherOnly(){
    for(int i=1;i<countOf(skies);++i){
        setup();Scenery s;
        reflected=i%2==0;
        CHECK(s.apply(false,i,player,0).ok && weather==skies[i].hash);
        for(Time t=1000;t<Scenery::duration;t+=1000)CHECK(!s.tick(t,true).msg);
        CHECK(s.remaining(299999)==1 && !s.tick(299999,true).msg);
        CHECK(s.tick(300000,true).ok && !weather && !s.active());
        s.tick(300001,true);s.stop();
        CHECK(calls(n::_SET_OVERRIDE_WEATHER)==1 && calls(n::CLEAR_OVERRIDE_WEATHER)==1);
        CHECK(!calls(n::_PAUSE_CLOCK_THIS_FRAME));noSpawn();
    }
    setup();Scenery s;
    CHECK(!s.apply(false,countOf(skies),player,0).ok && !s.apply(true,-1,player,0).ok);
    forced=key("rain");CHECK(!s.apply(false,7,player,0).ok);
    forced=0;secondary=key("fog");CHECK(!s.apply(false,7,player,0).ok);
    CHECK(!s.active() && !calls(n::_SET_OVERRIDE_WEATHER) && !calls(n::CLEAR_OVERRIDE_WEATHER));
    secondary=0;
    CHECK(s.apply(false,7,player,0).ok && s.apply(false,1,player,500).ok);
    CHECK(weather==key("sunny") && calls(n::CLEAR_OVERRIDE_WEATHER)==1);
    forced=key("rain");CHECK(s.tick(600,true).msg && !s.active());
    CHECK(calls(n::CLEAR_OVERRIDE_WEATHER)==1 && calls(n::_SET_OVERRIDE_WEATHER)==2);
}
void guardCoverage(){
    auto all=gates();
    all.insert(all.end(),extraGates.begin(),extraGates.end());
    for(auto g:{block(n::PLAYER_PED_ID,0),block(n::PLAYER_PED_ID,99),block(n::IS_PED_A_PLAYER,0),
            block(n::DOES_ENTITY_EXIST,0),block(n::IS_ENTITY_DEAD),block(n::GET_ENTITY_MODEL,0),
            block(n::_INVENTORY_GET_INVENTORY_ID_FROM_PED,2)})all.push_back(g);
    for(auto g:all){
        setup();Scenery s;
        deny(g);
        CHECK(!s.apply(true,2,player,0).ok && !s.apply(false,1,player,10).ok);
        CHECK(!s.active() && !calls(n::_SET_OVERRIDE_WEATHER) && !calls(n::CLEAR_OVERRIDE_WEATHER));
        if(g.id==identify(n::IS_PED_STILL) || g.id==identify(n::IS_PED_ON_MOUNT))continue;
        setup();both(s);deny(g);
        const bool mayClear=s.sameWorld();
        s.tick(40,true);s.tick(60,true);
        CHECK(!s.active() && !calls(n::_PAUSE_CLOCK_THIS_FRAME));
        CHECK(calls(n::CLEAR_OVERRIDE_WEATHER)==int(mayClear));
        CHECK(calls(n::_SET_OVERRIDE_WEATHER)==1);noSpawn();
        setup();
        s.tick(80,true);
        CHECK(!s.active() && !calls(n::_SET_OVERRIDE_WEATHER));
    }
    for(int i=0;i<4;++i){
        setup();Scenery s;both(s);
        if(i==0)set(n::GET_ENTITY_COORDS,Vec3{-111,-21,35});
        if(i==1)set(n::GET_ENTITY_COORDS,Vec3{NAN,0,25});
        s.tick(i==2?2000:50,i!=3);
        CHECK(!s.active() && !weather && calls(n::CLEAR_OVERRIDE_WEATHER)==1);
    }
    setup();Scenery s;both(s);
    set(n::IS_PED_STILL,0);CHECK(!inspect().ready() && !s.tick(30,true).msg);
    set(n::IS_PED_ON_MOUNT,1);set(n::IS_PED_ON_FOOT,0);set(n::IS_ENTITY_ATTACHED,1);
    CHECK(!inspect().ready() && !s.tick(40,true).msg && s.active());
    CHECK(calls(n::_PAUSE_CLOCK_THIS_FRAME)==1 && weather==key("sunny"));
    set(n::GET_MISSION_FLAG,1);CHECK(s.tick(50,true).msg && !s.active());
    set(n::GET_MISSION_FLAG,0);s.tick(60,true);
    CHECK(!s.active() && !weather && calls(n::_PAUSE_CLOCK_THIS_FRAME)==1);
    setup();both(s);
    for(Time t=1000;t<=300000;t+=1000)s.tick(t,true);
    CHECK(s.tick(300020,true).ok && s.rate==2 && !weather);
    CHECK(s.stop().ok && !s.active());
}
Keys toggle{true},back{false,true},enter{false,false,true,false,false,false,false,true},
     hold{false,false,false,false,false,false,false,true},down{false,false,false,true},
     left{false,false,false,false,false,true},right{false,false,false,false,false,false,true};
void route(Menu& m,int index){
    m.advance(toggle,1,true);
    for(int j=0;j<index;++j)m.advance(down,2+j,true);
    m.advance(enter,10,true);
}
void menuActions(){
    for(bool sky:{false,true})for(int interrupt=0;interrupt<5;++interrupt){
        setup();Menu m;route(m,3);CHECK(m.page==Page::Ambience);
        if(sky)m.advance(down,15,true);
        m.advance(enter,20,true);CHECK(m.changingScene() && m.cursor()==0);
        m.advance(down,30,true);m.advance(enter,40,true);
        CHECK(m.confirm);
        m.advance(hold,1100,true);CHECK(!m.scenery.active());
        m.advance({},1110,true);m.advance(hold,1120,true);m.advance(hold,2119,true);
        CHECK(!m.scenery.active());
        if(interrupt==1)set(n::GET_MISSION_FLAG,1);
        if(interrupt==2)set(n::SAVEGAME_IS_SAVE_PENDING,1);
        if(interrupt==3)set(n::GET_RANDOM_EVENT_FLAG,1);
        m.advance(hold,interrupt==4?4500:2120,true);
        CHECK(!m.open() && m.scenery.active()==!interrupt);
        CHECK(calls(n::_SET_OVERRIDE_WEATHER)==int(sky && !interrupt));
        if(!interrupt){
            for(int i=0;i<15;++i)m.advance(hold,2121+i*16,true);
            CHECK(!m.open() && calls(n::_SET_OVERRIDE_WEATHER)==int(sky));
            m.advance(toggle,2400,true);m.advance(enter,2410,true);
            while(m.ambience!=2)m.advance(down,2420,true);
            m.advance(enter,2450,true);
            CHECK(!m.open() && !m.scenery.active() && !weather);
        }
        noSpawn();
    }
    setup();Menu m;both(m.scenery);
    set(n::IS_PED_ON_FOOT,0);set(n::IS_PED_ON_MOUNT,1);
    m.advance({},100,true,true);m.advance({},120,true,true);
    CHECK(!m.scenery.active() && !m.open() && !weather && calls(n::CLEAR_OVERRIDE_WEATHER)==1);
    CHECK(!calls(n::_PAUSE_CLOCK_THIS_FRAME));
    setup();m={};both(m.scenery);
    forced=key("fog");m.advance({},100,true);
    CHECK(!m.scenery.active() && !calls(n::CLEAR_OVERRIDE_WEATHER) && !calls(n::_PAUSE_CLOCK_THIS_FRAME));
}
void notebook(){
    namespace fs=std::filesystem;
    setup();
    const auto dir=fs::absolute(fs::path("build")/("journal-test-"+std::to_string(GetCurrentProcessId())));
    CHECK(fs::create_directory(dir));
    Menu m;route(m,4);
    CHECK(m.page==Page::Sections && !m.journal.ready && !m.journal.toggle(0));
    m.journal.open(dir.c_str());
    CHECK(m.journal.ready && !m.journal.exists && !fs::exists(m.journal.folder));
    Time t=20;auto step=[&](Keys k){m.advance(k,t+=20,true);};
    for(int i=0;i<countOf(trails);++i){
        if(i%perSection==0){step(enter);CHECK(m.page==Page::Trails);}
        step(enter);CHECK(m.page==Page::Entry && m.depth==0 && m.trailId()==i);
        step(right);CHECK(m.depth==1);step(right);step(right);CHECK(m.depth==2);
        step(left);step(left);step(left);CHECK(!m.depth);
        step(enter);step(hold);step(hold);
        CHECK(!m.noteFailed && m.journal.visited(i) && m.journal.count()==i+1);
        step(back);
        if((i+1)%perSection==0)step(back);
        step(down);
    }
    Journal copy;
    copy.open(dir.c_str());CHECK(copy.exists && copy.ready && copy.count()==countOf(trails));
    CHECK(!copy.toggle(-1) && !copy.toggle(countOf(trails)));
    CHECK(copy.toggle(0) && !copy.visited(0) && !m.journal.toggle(1));
    copy.open(dir.c_str());CHECK(copy.count()==countOf(trails)-1 && !copy.visited(0));
    FILE* f=_wfopen(copy.file,L"wb");CHECK(f);std::fputs("foreign",f);std::fclose(f);
    CHECK(!copy.toggle(0));
    copy.open(dir.c_str());CHECK(!copy.ready && !copy.toggle(0) && fs::file_size(copy.file)==7);
    CHECK(fs::remove(copy.file) && fs::remove(copy.folder) && fs::remove(dir));
    CHECK(!calls(n::_SET_OVERRIDE_WEATHER) && !calls(n::_PAUSE_CLOCK_THIS_FRAME));noSpawn();
}
}
int main(){
    clockOnly();weatherOnly();guardCoverage();menuActions();notebook();
    std::printf("PASS: %d scenery/checklist fixtures, frame ratios, rollback, no auto-resume, all trails and local persistence\n",scenarios);
}
