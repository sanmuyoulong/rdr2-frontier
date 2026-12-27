#pragma once
#include "world.hpp"
namespace frontier {
enum class Page { Closed,Home,Horses,Bags,Hides,Guns,Guide };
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
        case Page::Home:return 4;
        case Page::Horses:return countOf(horses);
        case Page::Bags:return countOf(recipes);
        case Page::Hides:return 3;
        case Page::Guns:return countOf(weapons);
        default:return 0;
        }
    }
    int& cursor() {
        switch(page) {
        case Page::Horses:return horse;
        case Page::Bags:return recipe;
        case Page::Hides:return hide;
        case Page::Guns:return gun;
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
        else page=Page::Home;
    }
    void advance(const Keys& k,Time now,bool focused) {
        world.maintain(now);
        if(!focused) {close();toast={};return;}
        if(now>=until)toast={};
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
        if(now-lastKey>30000){close();return;}
        if(k.active())lastKey=now;
        if(k.back){back();return;}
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
            constexpr Page destinations[]={Page::Horses,Page::Bags,Page::Guns,Page::Guide};
            page=destinations[home];
        }else if(page==Page::Bags){page=Page::Hides;hide=0;}
        else if(valid(chosen())){resetConfirm();confirm=true;}
    }
};
} // namespace frontier
