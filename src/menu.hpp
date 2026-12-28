#pragma once
#include "scenery.hpp"
#include "journal.hpp"
namespace frontier {
enum class Page { Closed,Home,Horses,Bags,Hides,Guns,Ambience,Clock,Weather,Sections,Trails,Entry,Guide };
inline constexpr Page destinations[]={Page::Horses,Page::Bags,Page::Guns,Page::Ambience,Page::Sections,Page::Guide};
struct Keys {
    bool toggle=false,back=false,enter=false,down=false,up=false,left=false,right=false,held=false;
    bool active()const {return toggle||back||enter||down||up||left||right||held;}
};
struct Menu {
    Page page=Page::Closed;
    int home=0,horse=0,recipe=0,hide=0,gun=0,ped=0;
    bool confirm=false,released=false;
    Time heldSince=0,lastKey=0,until=0;
    Result toast{};
    World world{};
    Scenery scenery{};
    Journal journal{};
    int ambience=0,speed=0,weather=0,section=0,trail=0,depth=0;
    bool noteFailed=false;
    int trailId()const{return section*perSection+trail;}
    bool changingScene()const{return page==Page::Clock || page==Page::Weather;}
    static constexpr Time holdMs=1000;
    bool open()const{return page!=Page::Closed;}
    void resetConfirm(){confirm=false;released=false;heldSince=0;}
    void close(){
        world.cancel(); page=Page::Closed;ped=0;resetConfirm();
    }
    void notice(Result r,Time now) {toast=r;until=now+(r.advice?8500:(r.detail?5500:3800));}
    void done(Result r,Time now){close(); notice(r,now);}
    int size()const {
        switch(page) {
        case Page::Home:return countOf(destinations);
        case Page::Horses:return countOf(horses);
        case Page::Bags:return countOf(recipes);
        case Page::Hides:return 3;
        case Page::Guns:return countOf(weapons);
        case Page::Ambience:return 3;
        case Page::Clock:return countOf(rates);
        case Page::Weather:return countOf(skies);
        case Page::Sections:return countOf(sections);
        case Page::Trails:return perSection;
        default:return 0;
        }
    }
    int& cursor() {
        switch(page) {
        case Page::Horses:return horse;
        case Page::Bags:return recipe;
        case Page::Hides:return hide;
        case Page::Guns:return gun;
        case Page::Ambience:return ambience;
        case Page::Clock:return speed;
        case Page::Weather:return weather;
        case Page::Sections:return section;
        case Page::Trails:return trail;
        default:return home;
        }
    }
    Request chosen()const {
        if(page==Page::Horses)return {Kind::Horse,horse};
        if(page==Page::Hides)return {Kind::Carcass,recipes[recipe].hides[hide]};
        if(page==Page::Guns)return {Kind::Gun,gun};
        return {Kind::Horse,-1};
    }
    void back() {
        if(confirm){world.cancel();resetConfirm();return;}
        if(page==Page::Home)close();
        else if(page==Page::Hides)page=Page::Bags;
        else if(changingScene())page=Page::Ambience;
        else if(page==Page::Entry)page=Page::Trails;
        else if(page==Page::Trails)page=Page::Sections;
        else page=Page::Home;
    }
    void advance(const Keys& k,Time now,bool focused,bool stopKey=false) {
        world.maintain(now);
        if(stopKey && focused && scenery.active()){
            done(scenery.stop(),now);
            return;
        }
        const bool hadEffect=scenery.active();
        const auto update=scenery.tick(now,focused);
        if(!focused) {close();toast={};return;}
        if(now>=until)toast={};
        if(update.msg && !open())notice(update,now);
        if(k.toggle && open()){close();return;}
        if(!open() && !k.toggle)return;
        const auto state=inspect();
        if(!state.ready() || (ped && ped!=state.ped)) {
            const bool placingHorse=world.loading() && world.load.req.type==Kind::Horse;
            close();
            if(state.reason && (k.toggle || placingHorse))notice({state.reason},now);
            return;
        }
        if(!open()){page=Page::Home;ped=state.ped;lastKey=now;toast={};return;}
        if(changingScene() && (Scenery::interrupted() || (confirm && heldSince && now-lastKey>1500) ||
                               (confirm && hadEffect && !scenery.active()))){
            done({"状态有变化，已取消环境设置"},now);
            return;
        }
        if(now-lastKey>(page==Page::Entry?90000u:30000u)){close();return;}
        if(k.active())lastKey=now;
        if(k.back){back();return;}
        if(page==Page::Entry){
            if(k.right && depth<2)++depth;
            if(k.left && depth>0)--depth;
            if(k.enter)noteFailed=!journal.toggle(trailId());
            return;
        }
        if(world.loading()){
            Result r=world.tick(ped,now);
            if(r.msg)done(r,now);
            return;
        }
        if(confirm){
            if(!k.held){released=true;heldSince=0;return;}
            if(!released)return;
            if(!heldSince)heldSince=now;
            if(now-heldSince>=holdMs) {
                if(changingScene()){
                    done(scenery.apply(page==Page::Clock,cursor(),ped,now),now);
                    return;
                }
                Result r=world.start(chosen(),ped,now);
                if(r.msg)done(r,now);
            }
            return;
        }
        const int len=size();
        if(!len)return;
        const int step=k.up?-1:(k.down?1:(k.left?-6:(k.right?6:0)));
        if(step){
            if((k.left||k.right) && len<=6) return;
            cursor()=(cursor()+step+len)%len;
            return;
        }
        if(!k.enter)return;
        if(page==Page::Home){
            page=destinations[home];
        }else if(page==Page::Ambience){
            if(ambience==2){done(scenery.stop(),now);return;}
            page=ambience==0?Page::Clock:Page::Weather;
            cursor()=ambience==0?scenery.rate:scenery.sky;
        }else if(changingScene()){
            if(cursor()==0){done(scenery.apply(page==Page::Clock,0,ped,now),now);return;}
            resetConfirm();confirm=true;
        }else if(page==Page::Sections){page=Page::Trails;trail=0;
        }else if(page==Page::Trails){page=Page::Entry;depth=0;noteFailed=false;
        }else if(page==Page::Bags){page=Page::Hides;hide=0;}
        else if(valid(chosen())){resetConfirm();confirm=true;}
    }
};
} // namespace frontier
