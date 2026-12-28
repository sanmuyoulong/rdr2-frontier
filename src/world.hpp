#pragma once
#include "horse_spots.hpp"

namespace frontier {
using Time=std::uint64_t;
struct Guard {
    int ped{};
    const char* reason{};
    bool ready() const {return ped!=0 && !reason;}
};
inline bool offline() {
    return !n::NETWORK_IS_SESSION_ACTIVE() && !n::NETWORK_IS_IN_SESSION() &&
           !n::NETWORK_IS_GAME_IN_PROGRESS() && !n::NETWORK_IS_SESSION_STARTED();
}
// No game writes on this path. A missing/invalid gate is never treated as completed.
enum class Use { Menu, Roaming };
inline Guard inspect(Use use=Use::Menu) {
    if(!offline() || n::GET_IS_LOADING_SCREEN_ACTIVE() || n::IS_PLAYER_SWITCH_IN_PROGRESS() ||
       n::IS_PAUSE_MENU_ACTIVE() || !n::IS_SCREEN_FADED_IN())return {};
    const int player=n::PLAYER_ID(), p=n::PLAYER_PED_ID();
    if(player!=0 || p<=0 || !n::DOES_ENTITY_EXIST(p) || !n::IS_PED_A_PLAYER(p) ||
       n::_INVENTORY_GET_INVENTORY_ID_FROM_PED(p)!=1 || !n::IS_PLAYER_PLAYING(player) ||
       n::IS_ENTITY_DEAD(p) || n::IS_PED_FATALLY_INJURED(p))return {};
    if(n::SAVEGAME_IS_SAVE_PENDING())return {p,"正在保存进度，请稍后重试"};
    if(n::GET_MISSION_FLAG())return {p,"任务进行中，请在自由探索时使用"};
    if(!n::IS_PLAYER_CONTROL_ON(player) ||
       !n::IS_GAMEPLAY_CAM_RENDERING() || n::IS_CINEMATIC_CAM_RENDERING() ||
       n::_IS_IN_CINEMATIC_MODE() || n::_IS_PED_IN_ANY_CONVERSATION(p,false))
        return {p,"请等待过场或交谈结束再试"};
    if(n::GET_ENTITY_MODEL(p)!=key("player_zero"))return {p,"仅供亚瑟的新周目使用"};
    constexpr Hash hunt=key("hnt1");
    if(!n::MISSIONDATA_IS_VALID(hunt) || !n::MISSIONDATA_WAS_COMPLETED(hunt))
        return {p,"请先完成第二章何西阿狩猎任务"};
    if(n::GET_PLAYER_WANTED_LEVEL(player)!=0 || n::IS_PLAYER_BEING_ARRESTED(player,true) ||
       n::IS_PED_IN_COMBAT(p,0) || n::IS_PED_IN_MELEE_COMBAT(p) || n::IS_PED_SHOOTING(p) ||
       n::IS_PLAYER_FREE_AIMING(player) || n::IS_PED_IN_COVER(p,false,false) ||
       n::IS_ENTITY_ON_FIRE(p) || n::IS_PED_HOGTIED(p) || n::IS_PED_LASSOED(p))
        return {p,"请先脱离战斗、瞄准或通缉"};
    // Only ongoing scenery effects may follow the player on foot or horseback.
    // Opening the menu, starting an effect and placing anything still require a full stop.
    const bool riding=use==Use::Roaming && n::IS_PED_ON_MOUNT(p);
    if((!riding && (!n::IS_PED_ON_FOOT(p) || n::IS_PED_ON_MOUNT(p))) || n::IS_PED_IN_ANY_VEHICLE(p,true) ||
       n::_IS_PED_LEADING_HORSE(p) || n::IS_PED_USING_ANY_SCENARIO(p) ||
       n::IS_PED_CARRYING_SOMETHING(p) || n::IS_PED_GETTING_INTO_A_VEHICLE(p) ||
       n::IS_ENTITY_IN_WATER(p) || n::IS_PED_SWIMMING(p) || n::IS_PED_FALLING(p) ||
       n::IS_PED_RAGDOLL(p) || (!riding && n::IS_ENTITY_ATTACHED(p)) ||
       (use==Use::Menu && !n::IS_PED_STILL(p)) ||
       n::GET_INTERIOR_FROM_ENTITY(p)!=0)
        return {p,"请下马，在户外干地上站定"};
    if(auto r=spots::zone(n::GET_ENTITY_COORDS(p,true,true)))return {p,spots::explain[r].advice};
    return {p,nullptr};
}

inline bool ground(Vec3& pos,float base) {
    if(!coordsOK(pos))return false;
    alignas(8) float z=-9999, water=-9999;
    if(!n::GET_GROUND_Z_FOR_3D_COORD(pos.x,pos.y,base+4.f,&z,false) ||
       !std::isfinite(z) || std::fabs(z-base)>2.25f) return false;
    if(n::GET_WATER_HEIGHT_NO_WAVES(pos.x,pos.y,z+1.f,&water) &&
       (!std::isfinite(water) || water>=z-0.2f))return false;
    pos.z=z;
    return true;
}
inline bool findGround(int p,Kind kind,Vec3& out) {
    if(kind==Kind::Horse)return false; // Horses use the incremental search.
    const Vec3 here=n::GET_ENTITY_COORDS(p,true,true);
    if(!wilderness(here))return false;
    const float distance=kind==Kind::Carcass?5.f:3.5f;
    const float radius=kind==Kind::Gun?1.f:2.1f;
    for(float side:{0.f,-2.5f,2.5f}) {
        Vec3 v=n::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p,side,distance,0.f);
        if(!coordsOK(v) || std::fabs(sq(v.x-here.x)+sq(v.y-here.y)-sq(distance)-sq(side))>2.f ||
           !ground(v,here.z) || !wilderness(v) ||
           n::IS_POINT_ON_ROAD(v.x,v.y,v.z,0) ||
           n::IS_ANY_PED_NEAR_POINT(v.x,v.y,v.z,radius+0.7f) ||
           n::IS_ANY_VEHICLE_NEAR_POINT(v.x,v.y,v.z,radius+1.f) ||
           n::IS_POSITION_OCCUPIED(v.x,v.y,v.z+0.7f,radius,false,true,true,true,false,0,false))continue;
        bool flat=true;
        for(int i=0;i<4;++i) {
            Vec3 edge{v.x+(i<2?(i?-radius:radius):0.f),v.y+(i>=2?(i==2?-radius:radius):0.f),v.z};
            if(!ground(edge,v.z) || std::fabs(edge.z-v.z)>0.46f) {flat=false;break;}
        }
        if(flat){ v.z+=kind==Kind::Gun?0.25f:0.35f;out=v;return true; }
    }
    return false;
}

struct World {
    int pickup=0,owner=0,gunOnGround=-1;
    Vec3 placed{};
    Time expiry=0;
    spots::Search search{};
    struct Load { int ped=0; Request req{}; Hash model=0; int outfit=-1; Time deadline=0; } load;
    bool loading() const {return load.ped!=0;}
    bool waitingForGun(int idx) const {return pickup!=0 && gunOnGround==idx;}

    // On a session or world change, drop stale handles. Never remove arbitrary objects.
    void maintain(Time now) {
        if(!pickup)return;
        if(!offline() || n::GET_IS_LOADING_SCREEN_ACTIVE() || n::IS_PLAYER_SWITCH_IN_PROGRESS() ||
           owner!=n::PLAYER_PED_ID() || !n::DOES_ENTITY_EXIST(owner) || n::_INVENTORY_GET_INVENTORY_ID_FROM_PED(owner)!=1){
            pickup=0;return;
        }
        if(n::SAVEGAME_IS_SAVE_PENDING() || n::IS_PAUSE_MENU_ACTIVE() || !n::IS_SCREEN_FADED_IN())return;
        if(!n::DOES_PICKUP_EXIST(pickup)){pickup=0;return;}
        if(now<expiry && !n::HAS_PICKUP_BEEN_COLLECTED(pickup) && !n::GET_MISSION_FLAG())return;
        const auto pos=n::GET_PICKUP_COORDS(pickup);
        if(coordsOK(pos) && sq(pos.x-placed.x)+sq(pos.y-placed.y)+sq(pos.z-placed.z)<4.f)
            n::REMOVE_PICKUP(pickup);
        pickup=0;
    }
    void cancel() {
        if(!loading())return;
        if(offline() && !n::GET_IS_LOADING_SCREEN_ACTIVE() && !n::IS_PLAYER_SWITCH_IN_PROGRESS()){
            if(load.outfit>=0 && n::_IS_META_PED_OUTFIT_REQUEST_VALID(load.outfit))
                n::_RELEASE_META_PED_OUTFIT_REQUEST(load.outfit);
            n::SET_MODEL_AS_NO_LONGER_NEEDED(load.model);
        }
        load={};
    }
    Result gun(int p,int idx,Time now) {
        if(pickup)return {"已有待拾取的枪，请先拾取或等它消失"};
        const auto& w=weapons[idx];
        const Hash weapon=key(w.code);
        char name[80]{};
        std::snprintf(name,sizeof name,"pickup_%s",w.code);
        const Hash type=key(name);
        if(!n::IS_WEAPON_VALID(weapon) || !n::_IS_PICKUP_TYPE_VALID(type) ||
           n::GET_WEAPON_TYPE_FROM_PICKUP_TYPE(type)!=weapon)return {"拾取物与枪械不匹配，已取消"};
        if(n::HAS_PED_GOT_WEAPON(p,weapon,0,false) ||
           n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(1,weapon,false)!=0)
            return {"已持有或库存状态不明，未重复发放"};
        const Hash unlock=n::_GET_WEAPON_UNLOCK(weapon);
        if((!unlock && !w.early) || (unlock && !n::UNLOCK_IS_UNLOCKED(unlock)))
            return {"未确认商店解锁，请推进剧情后再试"};
        Vec3 v{};
        if(!findGround(p,Kind::Gun,v))return {"前方没有空地，请换个方向或位置"};
        if(n::DOES_PICKUP_OF_TYPE_EXIST_IN_AREA(type,v.x,v.y,v.z,20.f))
            return {"附近已有同款拾取物"};
        const auto safe=inspect();
        if(!safe.ready() || safe.ped!=p)return {"当前状态变化，已取消"};
        // One local, non-respawning ground placement, never give/equip a weapon.
        const int id=n::CREATE_PICKUP(type,v.x,v.y,v.z,8,0,false,0u,0,0.f,0);
        if(id==0 || id==-1)return {"游戏未创建拾取物"};
        pickup=id; gunOnGround=idx; owner=p; placed=v; expiry=now+60000;
        if(!n::DOES_PICKUP_EXIST(id))return {"未确认枪械位置，请先检查地面和武器轮盘"};
        return {"前方地面已放置枪械，请在一分钟内拾取",true};
    }
    Result start(Request q,int expectedPed,Time now) {
        if(!valid(q) || loading())return {"请求无效或正在处理中"};
        const auto safe=inspect();
        if(!safe.ready() || safe.ped!=expectedPed)return {safe.reason?safe.reason:"状态已变化，请重新打开菜单"};
        if(q.type==Kind::Gun)return gun(expectedPed,q.index,now);
        const bool horse=q.type==Kind::Horse;
        if(horse)search={};
        const Hash model=key(horse?horses[q.index].model:animals[q.index].model);
        if(!n::IS_MODEL_IN_CDIMAGE(model)||!n::IS_MODEL_VALID(model)||!n::IS_MODEL_A_PED(model))
            return {"本版游戏没有该模型"};
        load={expectedPed,q,model,-1,now+6500};
        n::REQUEST_MODEL(model,false);
        return {nullptr};
    }
    // Called synchronously, without yielding, for a newly returned local ped only.
    Result make(Vec3 v,Result placedHorse={}) {
        const float heading=n::GET_ENTITY_HEADING(load.ped);
        if(!std::isfinite(heading))return {"朝向异常，已取消"};
        int id=n::CREATE_PED(load.model,v.x,v.y,v.z,heading,false,false,false,false);
        if(id<=0 || !n::DOES_ENTITY_EXIST(id))return {"找到了空地，但游戏未创建实体"};
        if(id==load.ped || n::IS_PED_A_PLAYER(id))return {"生成对象指向玩家，已停止操作"};
        if(n::GET_ENTITY_MODEL(id)!=load.model)return {"生成模型与所选对象不符，已停止"};
        const bool horse=load.req.type==Kind::Horse;
        const auto reject=[&](const char* why)->Result {
            n::DELETE_PED(&id);
            return {why};
        };
        if(n::IS_PED_HUMAN(id))return reject("对象类型不符，已取消");
        if(horse) {
            n::_SET_RANDOM_OUTFIT_VARIATION(id,true);
            n::_SET_ANIMAL_IS_WILD(id,true);
            if(!n::_GET_ANIMAL_IS_WILD(id))return reject("野马状态未确认，已取消");
        } else {
            if(load.outfit>=0) {
                if(!n::_APPLY_PED_META_PED_OUTFIT(load.outfit,id,true,false))return reject("普通猎物外观加载失败");
            } else n::_EQUIP_META_PED_OUTFIT_PRESET(id,0,false);
            n::_SET_PED_QUALITY(id,2);
            n::SET_ENTITY_HEALTH(id,0,0);
            if(n::GET_ENTITY_HEALTH(id)!=0 || !n::IS_ENTITY_DEAD(id))return reject("未确认猎物死亡，已取消");
            n::_SET_PED_DAMAGE_CLEANLINESS(id,2);
            if(n::_GET_PED_DAMAGED(id))n::_SET_PED_DAMAGED(id,false);
            if(n::_GET_PED_QUALITY(id)!=2 || n::_GET_PED_DAMAGE_CLEANLINESS(id)!=2 ||
               n::_GET_PED_DAMAGED(id))return reject("毛皮质量未确认，已取消");
        }
        n::SET_PED_AS_NO_LONGER_NEEDED(&id);
        return horse ? placedHorse : Result{"猎物在前方，请检查星级再取皮",true};
    }
    Result tick(int currentPed,Time now) {
        if(!loading())return {nullptr};
        const auto finish=[&](Result r){cancel();return r;};
        const bool horse=load.req.type==Kind::Horse;
        if(now>=load.deadline)return finish({horse && search.initialized?"搜索空地超时，未生成马匹":"模型加载超时，未生成"});
        if(load.ped!=currentPed || !offline() || n::GET_IS_LOADING_SCREEN_ACTIVE() ||
           n::IS_PLAYER_SWITCH_IN_PROGRESS() || n::GET_MISSION_FLAG() || n::SAVEGAME_IS_SAVE_PENDING())
            return finish({"角色或模式已变化，已取消"});
        if(!n::HAS_MODEL_LOADED(load.model))return {nullptr};
        const Hash coat=horse?0:animals[load.req.index].outfit;
        if(coat) {
            if(load.outfit<0) {
                if(!n::_DOES_META_PED_OUTFIT_EXIST_FOR_PED_MODEL(coat,load.model))return finish({"未找到普通猎物外观"});
                load.outfit=n::_REQUEST_META_PED_OUTFIT(load.model,coat);
            }
            if(load.outfit<0 || !n::_IS_META_PED_OUTFIT_REQUEST_VALID(load.outfit))return finish({"外观请求无效"});
            if(!n::_HAS_META_PED_OUTFIT_LOADED(load.outfit))return {nullptr};
        }
        auto s=inspect();
        if(!s.ready() || s.ped!=load.ped)return finish({s.reason?s.reason:"环境变化，已取消"});
        Vec3 v{};
        if(horse) {
            const Result spot=search.step(s.ped,v);
            if(!spot.msg)return {};
            if(!spot.ok)return finish(spot);
            // Check the save and player gates again immediately before the sole spawn.
            const Guard final=inspect();
            if(!final.ready() || final.ped!=load.ped)
                return finish({final.reason?final.reason:"当前角色已变化，已取消"});
            return finish(make(v,spot));
        }
        if(!findGround(s.ped,load.req.type,v))return finish({"前方场地不合适，请离开道路和水边"});
        return finish(make(v));
    }
};
} // namespace frontier
