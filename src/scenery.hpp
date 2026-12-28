#pragma once
#include "world.hpp"

namespace frontier {
struct Rate { const char* name; int percent; };
inline constexpr Rate rates[]={
    {"原版流速",100},{"0.75 倍",75},{"0.5 倍",50},{"0.25 倍",25},{"0.1 倍",10}
};
struct Sky { const char* name; Hash hash; };
inline constexpr Sky skies[]={
    {"自然天气",0},{"晴天",key("sunny")},{"多云",key("clouds")},{"阴天",key("overcast")},
    {"薄雾",key("misty")},{"浓雾",key("fog")},{"毛毛雨",key("drizzle")},
    {"雨天",key("rain")},{"小雪",key("snowlight")}
};
static_assert(skies[1].hash==0x614A1F91 && skies[8].hash==0x23FB812B);

struct Scenery {
    static constexpr Time duration=300000;
    int owner=0,rate=0,sky=0,phase=0;
    Time expires=0,lastFrame=0;
    bool active()const {return rate || sky;}
    int remaining(Time now)const {return sky && expires>now?int((expires-now+999)/1000):0;}

    static bool interrupted() {
        return n::GET_RANDOM_EVENT_FLAG() || n::IS_MINIGAME_IN_PROGRESS() ||
               n::IS_PLAYER_TELEPORT_ACTIVE() || n::IS_SCREEN_FADING_OUT() || n::IS_SCREEN_FADING_IN();
    }
    // This query reports script weather, not necessarily the override layer.
    // Treat an unfamiliar value in either slot as a conflict. Never freeze,
    // replace the underlying forecast or clear persistent mission weather.
    static bool conflict(Hash ours) {
        alignas(8) Hash first=0,second=0;
        n::_GET_FORCED_WEATHER(&first,&second);
        return (first && first!=ours) || (second && second!=ours);
    }
    bool sameWorld()const {
        return owner>0 && offline() && !n::GET_IS_LOADING_SCREEN_ACTIVE() &&
               !n::IS_PLAYER_SWITCH_IN_PROGRESS() && n::PLAYER_PED_ID()==owner &&
               n::DOES_ENTITY_EXIST(owner) && n::_INVENTORY_GET_INVENTORY_ID_FROM_PED(owner)==1 &&
               n::GET_ENTITY_MODEL(owner)==key("player_zero");
    }
    bool releaseSky() {
        if(!sky)return true;
        const Hash current=skies[sky].hash;
        sky=0;expires=0;
        if(!sameWorld() || conflict(current))return false;
        n::CLEAR_OVERRIDE_WEATHER();
        return true;
    }
    Result stop() {
        const bool cleared=releaseSky();
        *this={};
        if(!cleared)return {"环境已切换，已停止干预",false,"未清除其他脚本可能接管的天气。"};
        return {"已停止减速和临时天气",true};
    }
    Result apply(bool clock,int choice,int ped,Time now) {
        if(choice<0 || choice>=(clock?countOf(rates):countOf(skies)))return {"选项无效"};
        const auto gate=inspect();
        if(!gate.ready() || gate.ped!=ped || (active() && owner!=ped) || interrupted()){
            stop();
            return {"状态有变化，环境设置已取消"};
        }
        if((!clock && !releaseSky()) || conflict(skies[sky].hash)){
            *this={};return {"检测到脚本天气，已停止干预"};
        }
        if(!clock){
            if(choice){
                n::_SET_OVERRIDE_WEATHER(skies[choice].hash);
                sky=choice;
                expires=now+duration;
            }
        }else{
            rate=choice;phase=0;
        }
        owner=active()?ped:0;lastFrame=now;
        if(!choice)return {clock?"已停止时钟减速":"已撤销临时天气",true};
        return {clock?"时钟减速已开启":"已请求临时天气，最多五分钟",true,
                "任务、保存或切出游戏时停用，不自动重开。"};
    }
    Result tick(Time now,bool focused) {
        if(!active())return {};
        // Never clear a new world's override using an old session's state.
        if(!sameWorld()){*this={};return {};}
        const auto state=inspect(Use::Roaming);
        if(!focused || !state.ready() || owner!=state.ped || now-lastFrame>1500 || interrupted()){
            const auto ended=stop();
            if(!ended.ok)return ended;
            return {"已退出时间与天气设置",true,"恢复自由探索后可手动开启。"};
        }
        lastFrame=now;
        Result event{};
        if(conflict(skies[sky].hash)){
            *this={};return {"检测到脚本天气，已停止干预"};
        }else if(sky && now>=expires){
            event=releaseSky()?Result{"五分钟已到，已撤销临时天气",true}
                              :Result{"天气状态已变化，已停止干预"};
        }
        if(rate){
            // Duty cycle only. No time/date writes, persistent pauses, or timescale edits.
            phase+=100-rates[rate].percent;
            if(phase>=100){phase-=100;n::_PAUSE_CLOCK_THIS_FRAME(true);}
        }
        if(!active())owner=0;
        return event;
    }
};
} // namespace frontier
