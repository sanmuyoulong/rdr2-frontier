// Headless tests. Link only this translation unit, never ScriptHook or the game.
#include "world.hpp"
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>

using namespace frontier;

namespace {
int scenarios = 0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "case %d, line %d: %s\n", scenarios, __LINE__, #x); std::exit(1); } } while (0)
constexpr int player = 17, spawned = 83, item = 91, outfit = 25;
constexpr Request horse{Kind::Horse,0}, deer{Kind::Carcass,Deer}, gun{Kind::Gun,0};
constexpr Vec3 origin{500.f, 300.f, 25.f};
static_assert(key("pickup_weapon_rifle_varmint") == 0x65E64295);
static_assert(key("weapon_rifle_varmint") == 0xDDF7BC1E);

// Exercise the actual generated wrappers. Probe once when registering a mock
// so tests do not maintain a second copy of the game's native hash table.
using Handler = std::function<void()>;
struct Fake {
    std::map<Slot,Handler> handlers;
    std::map<Slot,int> counts;
    std::vector<Slot> args;
    Slot id{}, result[3]{};
    bool probing{};
    Hash model{};
    Vec3 position{}, pickupPosition{};
    int quality{}, cleanliness{}, health = 100;
    bool wild{}, damaged = true;
} sim;

template<class T> T arg(size_t i) {
    CHECK(i < sim.args.size());
    T value{};
    std::memcpy(&value, &sim.args[i], sizeof value);
    return value;
}
template<class T> void reply(T value) {
    static_assert(sizeof value <= sizeof sim.result);
    std::memcpy(sim.result, &value, sizeof value);
}
template<class R, class... A> Slot identify(R (*fn)(A...)) {
    sim.probing = true;
    fn(A{}...);
    sim.probing = false;
    return sim.id;
}
template<class Fn> void on(Fn fn, Handler handler) { sim.handlers[identify(fn)] = handler; }
template<class Fn, class T> void set(Fn fn, T value) { on(fn, [value]{ reply(value); }); }
template<class Fn> int calls(Fn fn) { return sim.counts[identify(fn)]; }
void noSpawn() {
    CHECK(!calls(n::CREATE_PED) && !calls(n::CREATE_PICKUP));
    CHECK(!calls(n::DELETE_PED) && !calls(n::SET_ENTITY_HEALTH) && !calls(n::REMOVE_PICKUP));
}

// Each value is sufficient on its own to bar a pending action.
struct Gate { Slot id; int deny; };
template<class Fn> Gate block(Fn fn, int value = 1) { return {identify(fn), value}; }
const std::vector<Gate>& gates() {
    static const std::vector<Gate> list{
        block(n::NETWORK_IS_SESSION_ACTIVE), block(n::NETWORK_IS_IN_SESSION),
        block(n::NETWORK_IS_GAME_IN_PROGRESS), block(n::NETWORK_IS_SESSION_STARTED),
        block(n::GET_IS_LOADING_SCREEN_ACTIVE), block(n::IS_PLAYER_SWITCH_IN_PROGRESS),
        block(n::IS_PAUSE_MENU_ACTIVE), block(n::IS_SCREEN_FADED_IN,0),
        block(n::PLAYER_ID), block(n::IS_PLAYER_PLAYING,0),
        block(n::IS_PED_FATALLY_INJURED), block(n::GET_MISSION_FLAG),
        block(n::SAVEGAME_IS_SAVE_PENDING), block(n::IS_PLAYER_CONTROL_ON,0),
        block(n::IS_GAMEPLAY_CAM_RENDERING,0), block(n::IS_CINEMATIC_CAM_RENDERING),
        block(n::_IS_IN_CINEMATIC_MODE), block(n::_IS_PED_IN_ANY_CONVERSATION),
        block(n::MISSIONDATA_IS_VALID,0), block(n::MISSIONDATA_WAS_COMPLETED,0),
        block(n::GET_PLAYER_WANTED_LEVEL), block(n::IS_PLAYER_BEING_ARRESTED),
        block(n::IS_PED_IN_COMBAT), block(n::IS_PED_IN_MELEE_COMBAT),
        block(n::IS_PED_SHOOTING), block(n::IS_PLAYER_FREE_AIMING),
        block(n::IS_PED_IN_COVER), block(n::IS_ENTITY_ON_FIRE),
        block(n::IS_PED_HOGTIED), block(n::IS_PED_LASSOED),
        block(n::IS_PED_ON_FOOT,0), block(n::IS_PED_ON_MOUNT),
        block(n::IS_PED_IN_ANY_VEHICLE), block(n::_IS_PED_LEADING_HORSE),
        block(n::IS_PED_CARRYING_SOMETHING), block(n::IS_PED_GETTING_INTO_A_VEHICLE),
        block(n::IS_PED_USING_ANY_SCENARIO), block(n::IS_ENTITY_IN_WATER),
        block(n::IS_PED_SWIMMING), block(n::IS_PED_FALLING),
        block(n::IS_PED_RAGDOLL), block(n::IS_ENTITY_ATTACHED),
        block(n::IS_PED_STILL,0), block(n::GET_INTERIOR_FROM_ENTITY),
        block(n::GET_INTERIOR_AT_COORDS), block(n::_GET_MAP_ZONE_AT_COORDS)
    };
    return list;
}
void deny(Gate gate) { sim.handlers[gate.id] = [gate]{ reply(gate.deny); }; }

void reset() {
    ++scenarios;
    sim = Fake{};
    for (auto gate : gates()) sim.handlers[gate.id] = [gate]{ reply(int(!gate.deny)); };
    set(n::PLAYER_PED_ID,player);
    set(n::_INVENTORY_GET_INVENTORY_ID_FROM_PED,1);
    on(n::DOES_ENTITY_EXIST,[]{ reply(int(arg<int>(0)==player || arg<int>(0)==spawned)); });
    on(n::IS_PED_A_PLAYER,[]{ reply(int(arg<int>(0)==player)); });
    on(n::IS_ENTITY_DEAD,[]{ reply(int(arg<int>(0)==spawned && !sim.health)); });
    on(n::GET_ENTITY_MODEL,[]{ reply(arg<int>(0)==player ? key("player_zero") : sim.model); });
    on(n::MISSIONDATA_WAS_COMPLETED,[]{ CHECK(arg<Hash>(0)==key("hnt1")); reply(1); });
    set(n::GET_ENTITY_COORDS,origin);
    set(n::GET_ENTITY_HEADING,0.f);
    on(n::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,[]{
        CHECK(arg<int>(0)==player);
        reply(Vec3{origin.x+arg<float>(1),origin.y+arg<float>(2),origin.z+arg<float>(3)});
    });
    on(n::GET_GROUND_Z_FOR_3D_COORD,[]{ *arg<float*>(3)=origin.z; reply(1); });
    set(n::GET_WATER_HEIGHT_NO_WAVES,0);
    set(n::IS_POINT_ON_ROAD,0);
    set(n::IS_ANY_PED_NEAR_POINT,0);
    set(n::IS_ANY_VEHICLE_NEAR_POINT,0);
    set(n::IS_POSITION_OCCUPIED,0);
    set(n::IS_MODEL_IN_CDIMAGE,1);
    set(n::IS_MODEL_VALID,1);
    set(n::IS_MODEL_A_PED,1);
    on(n::REQUEST_MODEL,[]{ CHECK(!arg<int>(1)); sim.model=arg<Hash>(0); });
    set(n::HAS_MODEL_LOADED,1);
    on(n::SET_MODEL_AS_NO_LONGER_NEEDED,[]{ CHECK(arg<Hash>(0)==sim.model); });
    on(n::CREATE_PED,[]{
        CHECK(sim.args.size()==9 && arg<Hash>(0)==sim.model);
        for (int i=5; i<9; ++i) CHECK(!arg<int>(i));
        sim.health=100; sim.quality=sim.cleanliness=0;
        sim.damaged=true; sim.wild=false;
        sim.position={arg<float>(1),arg<float>(2),arg<float>(3)};
        reply(spawned);
    });
    auto relinquish = []{ int *id=arg<int*>(0); CHECK(*id==spawned); *id=0; };
    on(n::DELETE_PED,relinquish);
    on(n::SET_PED_AS_NO_LONGER_NEEDED,relinquish);
    set(n::IS_PED_HUMAN,0);
    on(n::_SET_RANDOM_OUTFIT_VARIATION,[]{ CHECK(arg<int>(0)==spawned); });
    on(n::_SET_ANIMAL_IS_WILD,[]{ CHECK(arg<int>(0)==spawned); sim.wild=arg<int>(1); });
    on(n::_GET_ANIMAL_IS_WILD,[]{ reply(int(sim.wild)); });
    set(n::_DOES_META_PED_OUTFIT_EXIST_FOR_PED_MODEL,1);
    on(n::_REQUEST_META_PED_OUTFIT,[]{
        bool match=false;
        for(auto a:animals) if(key(a.model)==sim.model && a.outfit && a.outfit==arg<Hash>(1))match=true;
        CHECK(arg<Hash>(0)==sim.model && match);
        reply(outfit);
    });
    set(n::_IS_META_PED_OUTFIT_REQUEST_VALID,1);
    set(n::_HAS_META_PED_OUTFIT_LOADED,1);
    on(n::_APPLY_PED_META_PED_OUTFIT,[]{ CHECK(arg<int>(0)==outfit && arg<int>(1)==spawned); reply(1); });
    on(n::_RELEASE_META_PED_OUTFIT_REQUEST,[]{ CHECK(arg<int>(0)==outfit); });
    on(n::_EQUIP_META_PED_OUTFIT_PRESET,[]{ CHECK(arg<int>(0)==spawned && arg<int>(1)==0); });
    on(n::_SET_PED_QUALITY,[]{ CHECK(arg<int>(0)==spawned); sim.quality=arg<int>(1); });
    on(n::_GET_PED_QUALITY,[]{ reply(sim.quality); });
    on(n::SET_ENTITY_HEALTH,[]{ CHECK(arg<int>(0)==spawned && !arg<int>(2)); sim.health=arg<int>(1); });
    on(n::GET_ENTITY_HEALTH,[]{ reply(sim.health); });
    on(n::_SET_PED_DAMAGE_CLEANLINESS,[]{ CHECK(arg<int>(0)==spawned); sim.cleanliness=arg<int>(1); });
    on(n::_GET_PED_DAMAGE_CLEANLINESS,[]{ reply(sim.cleanliness); });
    on(n::_SET_PED_DAMAGED,[]{ CHECK(arg<int>(0)==spawned); sim.damaged=arg<int>(1); });
    on(n::_GET_PED_DAMAGED,[]{ reply(int(sim.damaged)); });
    set(n::IS_WEAPON_VALID,1);
    set(n::_IS_PICKUP_TYPE_VALID,1);
    on(n::GET_WEAPON_TYPE_FROM_PICKUP_TYPE,[]{
        for (auto w : weapons)
            if (arg<Hash>(0)==key((std::string("pickup_")+w.code).c_str())) return reply(key(w.code));
        CHECK(false);
    });
    on(n::HAS_PED_GOT_WEAPON,[]{ CHECK(arg<int>(0)==player && !arg<int>(3)); reply(0); });
    on(n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID,[]{ CHECK(arg<int>(0)==1); reply(0); });
    set(n::_GET_WEAPON_UNLOCK,0u);
    set(n::UNLOCK_IS_UNLOCKED,0);
    set(n::DOES_PICKUP_OF_TYPE_EXIST_IN_AREA,0);
    on(n::CREATE_PICKUP,[]{
        CHECK(sim.args.size()==11 && arg<int>(4)==8);
        for (int i=5; i<11; ++i) CHECK(sim.args[i]==0);
        sim.pickupPosition=sim.position={arg<float>(1),arg<float>(2),arg<float>(3)};
        reply(item);
    });
    set(n::DOES_PICKUP_EXIST,1);
    set(n::HAS_PICKUP_BEEN_COLLECTED,0);
    on(n::GET_PICKUP_COORDS,[]{ CHECK(arg<int>(0)==item); reply(sim.pickupPosition); });
    on(n::REMOVE_PICKUP,[]{ CHECK(arg<int>(0)==item); });
}

void guards() {
    reset();
    CHECK(inspect().ready());
    auto reject = []{
        CHECK(!inspect().ready());
        World w;
        for (auto request : {gun,horse,deer}) CHECK(w.start(request,player,0).msg);
        CHECK(!w.loading() && !calls(n::REQUEST_MODEL));
        noSpawn();
    };
    for (auto gate : gates()) { reset(); deny(gate); reject(); }
    for (auto gate : {block(n::PLAYER_PED_ID,0),block(n::IS_PED_A_PLAYER,0),
        block(n::DOES_ENTITY_EXIST,0),block(n::IS_ENTITY_DEAD),
        block(n::_INVENTORY_GET_INVENTORY_ID_FROM_PED,2),block(n::GET_ENTITY_MODEL,0)}) {
        reset(); deny(gate); reject();
    }
    for (Vec3 pos : {Vec3{-111,-21,35},Vec3{NAN,0,20},Vec3{400,0,INFINITY},Vec3{400,0,-200},
                     Vec3{1600,-4500,20}}) {
        reset(); set(n::GET_ENTITY_COORDS,pos); reject();
    }
    reset();
    World w;
    CHECK(w.start(horse,player+1,0).msg);
    for (Request bad : {Request{Kind::Horse,-1},Request{Kind::Carcass,countOf(animals)},
                        Request{Kind::Gun,countOf(weapons)},Request{Kind(99),0}})
        CHECK(w.start(bad,player,0).msg);
    CHECK(!calls(n::REQUEST_MODEL));
    noSpawn();
}

World begin(Request request) {
    World w;
    CHECK(!w.start(request,player,100).msg && w.loading());
    CHECK(w.start(request,player,100).msg && calls(n::REQUEST_MODEL)==1);
    return w;
}
// A pending search has no visible side effects. Do not count wait frames as success.
Result scanHorse(World& w) {
    for (int frame=0; frame<40; ++frame) {
        CHECK(w.loading());
        const auto result=w.tick(player,120+frame*16);
        if (result.msg) {
            CHECK(!w.loading() && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
            if (result.ok) {
                CHECK(calls(n::CREATE_PED)==1 && calls(n::_SET_ANIMAL_IS_WILD)==1 && sim.wild);
                CHECK(calls(n::SET_PED_AS_NO_LONGER_NEEDED)==1 && !calls(n::DELETE_PED));
                CHECK(!calls(n::CREATE_PICKUP) && !calls(n::SET_ENTITY_HEALTH));
            } else noSpawn();
            return result;
        }
        CHECK(w.loading() && !result.ok);
        CHECK(!calls(n::SET_MODEL_AS_NO_LONGER_NEEDED));
        noSpawn();
    }
    CHECK(false);
    return {nullptr};
}
void loadingAndTerrain() {
    for (auto gate : {block(n::IS_MODEL_IN_CDIMAGE,0),block(n::IS_MODEL_VALID,0),block(n::IS_MODEL_A_PED,0)}) {
        reset(); deny(gate);
        World w;
        CHECK(w.start(horse,player,100).msg && !w.loading() && !calls(n::REQUEST_MODEL));
        noSpawn();
    }
    for (bool waitingForOutfit : {false,true}) {
        reset(); auto w=begin(waitingForOutfit ? deer : horse);
        set(n::HAS_MODEL_LOADED,int(waitingForOutfit));
        set(n::_HAS_META_PED_OUTFIT_LOADED,0);
        CHECK(!w.tick(player,200).msg && !w.tick(player,6599).msg && w.loading());
        CHECK(w.tick(player,6600).msg && !w.loading());
        w.cancel();
        CHECK(calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
        CHECK(calls(n::_REQUEST_META_PED_OUTFIT)==int(waitingForOutfit));
        CHECK(calls(n::_RELEASE_META_PED_OUTFIT_REQUEST)==int(waitingForOutfit));
        noSpawn();
    }
    for (auto gate : {block(n::NETWORK_IS_IN_SESSION),block(n::IS_PLAYER_SWITCH_IN_PROGRESS),
                      block(n::GET_IS_LOADING_SCREEN_ACTIVE)}) {
        reset(); auto w=begin(deer);
        set(n::_HAS_META_PED_OUTFIT_LOADED,0);
        CHECK(!w.tick(player,101).msg);
        deny(gate);
        set(n::_HAS_META_PED_OUTFIT_LOADED,1);
        CHECK(w.tick(player,102).msg && !w.loading());
        CHECK(!calls(n::_RELEASE_META_PED_OUTFIT_REQUEST) && !calls(n::SET_MODEL_AS_NO_LONGER_NEEDED));
        noSpawn();
    }
    reset(); auto w=begin(horse);
    CHECK(w.tick(player+1,101).msg && !w.loading());
    noSpawn();
    auto reject = [](World& v){ CHECK(!scanHorse(v).ok); };
    for (auto gate : {block(n::GET_MISSION_FLAG),block(n::SAVEGAME_IS_SAVE_PENDING),
            block(n::GET_GROUND_Z_FOR_3D_COORD,0),block(n::IS_POINT_ON_ROAD),
            block(n::IS_ANY_PED_NEAR_POINT),block(n::IS_ANY_VEHICLE_NEAR_POINT),block(n::IS_POSITION_OCCUPIED)}) {
        reset(); w=begin(horse); deny(gate); reject(w);
    }
    reset(); w=begin(horse);
    on(n::GET_WATER_HEIGHT_NO_WAVES,[]{ *arg<float*>(3)=origin.z; reply(1); }); reject(w);
    reset(); w=begin(horse);
    on(n::GET_GROUND_Z_FOR_3D_COORD,[]{ *arg<float*>(3)=arg<float>(0)-origin.x+origin.z; reply(1); }); reject(w);
    reset(); w=begin(horse);
    set(n::GET_ENTITY_HEADING,float(NAN)); reject(w);
}

void horseSearch() {
    // Heading uses degrees counterclockwise from north. First clear candidate
    // should still spawn immediately and remain a single local wild horse.
    reset(); auto w=begin(horse);
    set(n::GET_ENTITY_HEADING,90.f);
    CHECK(w.tick(player,120).ok && !w.loading() && sim.wild);
    CHECK(std::fabs(sim.position.x-(origin.x-10))<.01f && std::fabs(sim.position.y-origin.y)<.01f);
    CHECK(calls(n::CREATE_PED)==1 && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);

    for (Vec3 clear : {Vec3{10,0,0},Vec3{0,-10,0},Vec3{0,6,0},Vec3{0,13,0},Vec3{0,16,0}}) {
        reset(); w=begin(horse);
        on(n::IS_POINT_ON_ROAD,[clear]{
            const float dx=arg<float>(0)-origin.x, dy=arg<float>(1)-origin.y;
            CHECK(std::hypot(dx,dy)>1.f);
            reply(int(std::hypot(dx-clear.x,dy-clear.y)>.1f));
        });
        CHECK(scanHorse(w).ok && calls(n::IS_POINT_ON_ROAD)>1);
        CHECK(std::fabs(sim.position.x-origin.x-clear.x)<.1f);
        CHECK(std::fabs(sim.position.y-origin.y-clear.y)<.1f);
    }
    // The player's origin is a metre above the local ground. A gentle
    // downhill grade puts the first destination 2.4m below that origin.
    reset(); w=begin(horse);
    on(n::GET_GROUND_Z_FOR_3D_COORD,[]{
        *arg<float*>(3)=origin.z-1.f-.14f*(arg<float>(1)-origin.y);
        reply(1);
    });
    CHECK(scanHorse(w).ok);
    CHECK(std::fabs(sim.position.y-origin.y-10.f)<.01f && sim.position.z<origin.z-1.4f);

    // Every candidate is a road. Prove all four rings are distinct, the
    // angle count is complete, and work is bounded even in the worst case.
    reset(); w=begin(horse);
    std::vector<Vec3> points;
    int rings[4]{};
    on(n::IS_POINT_ON_ROAD,[&]{
        Vec3 v{arg<float>(0)-origin.x,arg<float>(1)-origin.y,0.f};
        const float r=std::hypot(v.x,v.y);
        constexpr float radii[]={10.f,6.f,13.f,16.f};
        int ring=0;
        while (ring<4 && std::fabs(r-radii[ring])>.05f) ++ring;
        CHECK(ring<4);
        ++rings[ring];
        for (auto prev : points) CHECK(std::hypot(v.x-prev.x,v.y-prev.y)>.1f);
        points.push_back(v);
        reply(1);
    });
    std::string roadMessage;
    for (int frame=0; frame<40 && w.loading(); ++frame) {
        const size_t before=points.size();
        auto r=w.tick(player,120+frame*16);
        CHECK(points.size()-before<=4 && !r.ok);
        if (r.msg) {
            roadMessage=std::string(r.msg)+(r.detail?r.detail:"");
            CHECK(!w.loading());
        } else CHECK(w.loading());
        noSpawn();
    }
    CHECK(!w.loading() && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
    CHECK(points.size()==64 && roadMessage.find("64")!=std::string::npos);
    for (auto count : rings) CHECK(count==16);

    // A dry player can still be surrounded by water, buildings or a town.
    reset(); w=begin(horse);
    on(n::GET_WATER_HEIGHT_NO_WAVES,[]{
        *arg<float*>(3)=origin.z+.3f;
        reply(int(std::hypot(arg<float>(0)-origin.x,arg<float>(1)-origin.y)>1.f));
    });
    auto wet=scanHorse(w);
    CHECK(!wet.ok && std::string(wet.msg)+(wet.detail?wet.detail:"")!=roadMessage);
    for (auto fn : {identify(n::GET_INTERIOR_AT_COORDS),identify(n::_GET_MAP_ZONE_AT_COORDS)}) {
        reset(); w=begin(horse);
        sim.handlers[fn]=[]{ reply(int(std::hypot(arg<float>(0)-origin.x,arg<float>(1)-origin.y)>1.f)); };
        CHECK(!scanHorse(w).ok);
    }
    // Just outside Horseshoe Overlook. The only off-road points lie in camp.
    reset();
    set(n::GET_ENTITY_COORDS,Vec3{-111,-207,origin.z});
    w=begin(horse);
    on(n::IS_POINT_ON_ROAD,[]{ reply(int(std::hypot(arg<float>(0)+111,arg<float>(1)+21)>=185)); });
    CHECK(!scanHorse(w).ok);
}

void interruptHorseSearch() {
    for (auto stop : {Gate{0,0},block(n::NETWORK_IS_IN_SESSION),block(n::GET_MISSION_FLAG),
            block(n::SAVEGAME_IS_SAVE_PENDING),block(n::IS_PED_STILL,0)}) {
        reset(); auto w=begin(horse);
        set(n::IS_POINT_ON_ROAD,1);
        CHECK(!w.tick(player,120).msg && w.loading() && calls(n::IS_POINT_ON_ROAD)==4);
        noSpawn();
        set(n::IS_POINT_ON_ROAD,0);
        if (!stop.id) w.cancel();
        else {
            deny(stop);
            auto r=w.tick(player,136);
            CHECK(r.msg && !r.ok);
            deny({stop.id,int(!stop.deny)});
        }
        CHECK(!w.loading() && !w.tick(player,152).msg && calls(n::IS_POINT_ON_ROAD)==4);
        w.cancel();
        CHECK(calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==int(stop.id!=identify(n::NETWORK_IS_IN_SESSION)));
        noSpawn();
        // The next valid request restarts at the first candidate.
        CHECK(!w.start(horse,player,40000).msg && w.tick(player,40016).ok);
        CHECK(calls(n::CREATE_PED)==1 && sim.wild && sim.position.y==origin.y+10.f);
    }
}

void horseSafetyAndReports(){
    auto contains=[](const char *text,const char *part){return text && std::string(text).find(part)!=std::string::npos;};
    reset();auto w=begin(horse);
    on(n::IS_POINT_ON_ROAD,[]{ reply(int(arg<float>(1)>=origin.y)); });
    set(n::IS_POSITION_OCCUPIED,1);
    auto blocked=scanHorse(w);
    CHECK(!blocked.ok && contains(blocked.msg,"64") && contains(blocked.detail,"道路") &&
          contains(blocked.detail,"占用") && blocked.advice);
    CHECK(w.search.rejected[spots::Road]+w.search.rejected[spots::Obstacle]==64);
    reset();w=begin(horse);
    set(n::GET_GROUND_Z_FOR_3D_COORD,0);
    auto badHeight=scanHorse(w);
    CHECK(!badHeight.ok && contains(badHeight.msg,"脚下") && contains(badHeight.detail,"未读取"));
    reset();w=begin(horse);
    on(n::GET_GROUND_Z_FOR_3D_COORD,[]{
        if(arg<float>(2)<origin.z+10.f){reply(0);return;}
        *arg<float*>(3)=origin.z; reply(1);
    });
    CHECK(scanHorse(w).ok);
    // Water affects just one corner of the first footprint.
    reset();w=begin(horse);
    on(n::GET_WATER_HEIGHT_NO_WAVES,[]{
        *arg<float*>(3)=origin.z;
        reply(int(std::fabs(arg<float>(0)-origin.x-.8f)<.01f &&
                  std::fabs(arg<float>(1)-origin.y-11.25f)<.01f));
    });
    auto nearby=scanHorse(w);
    CHECK(nearby.ok && contains(nearby.msg,"6 米") && w.search.rejected[spots::Wet]==1);
    // A clear candidate is discarded when the save starts just before CREATE_PED.
    reset();w=begin(horse);
    bool saving=false;
    on(n::SAVEGAME_IS_SAVE_PENDING,[&]{ reply(int(saving)); });
    on(n::IS_POSITION_OCCUPIED,[&]{saving=true; reply(0);});
    CHECK(!scanHorse(w).ok && saving);
    // A previous direction must not be used after a turn or a teleport.
    for(bool turn : {false,true}){
        reset();w=begin(horse);
        set(n::IS_POINT_ON_ROAD,1);
        CHECK(!w.tick(player,101).msg && w.loading());
        set(n::IS_POINT_ON_ROAD,0);
        if(turn)set(n::GET_ENTITY_HEADING,180.f);
        else set(n::GET_ENTITY_COORDS,Vec3{origin.x+3,origin.y,origin.z});
        CHECK(!scanHorse(w).ok);
    }
    reset();w=begin(horse);set(n::IS_POINT_ON_ROAD,1);
    CHECK(!w.tick(player,101).msg && w.loading());
    auto timeout=w.tick(player,6600);
    CHECK(!timeout.ok && contains(timeout.msg,"搜索") && !w.loading());noSpawn();
}

void animalsAndRollback() {
    reset(); auto w=begin(horse);
    CHECK(w.tick(player,200).ok && !w.loading());
    CHECK(sim.model==key(horses[0].model) && sim.wild && sim.position.y==origin.y+10.f);
    CHECK(calls(n::SET_PED_AS_NO_LONGER_NEEDED)==1 && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
    CHECK(!calls(n::SET_ENTITY_HEALTH) && !calls(n::DELETE_PED));
    CHECK(!w.start(deer,player,201).msg && w.loading());
    w.cancel();
    CHECK(calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==2);
    for (int animal : {Deer,Iguana}) {
        reset(); w=begin({Kind::Carcass,animal});
        CHECK(w.tick(player,200).ok && !w.loading());
        CHECK(sim.model==key(animals[animal].model) && sim.position.y==origin.y+5.f);
        CHECK(sim.health==0 && sim.quality==2 && sim.cleanliness==2 && !sim.damaged);
        CHECK(calls(n::_RELEASE_META_PED_OUTFIT_REQUEST)==int(animal==Deer));
        CHECK(calls(n::_EQUIP_META_PED_OUTFIT_PRESET)==int(animal==Iguana));
        CHECK(calls(n::SET_PED_AS_NO_LONGER_NEEDED)==1 && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
        CHECK(!calls(n::DELETE_PED) && !calls(n::_SET_ANIMAL_IS_WILD));
    }
    for (int id : {0,-1,player}) {
        reset(); w=begin(deer); set(n::CREATE_PED,id);
        CHECK(!w.tick(player,200).ok && !w.loading());
        CHECK(!calls(n::DELETE_PED) && !calls(n::SET_ENTITY_HEALTH));
        CHECK(calls(n::_RELEASE_META_PED_OUTFIT_REQUEST)==1);
    }
    for (auto gate : {block(n::_GET_ANIMAL_IS_WILD,0),block(n::IS_PED_HUMAN),
        block(n::_APPLY_PED_META_PED_OUTFIT,0),block(n::GET_ENTITY_HEALTH),
        block(n::_GET_PED_DAMAGE_CLEANLINESS),block(n::_GET_PED_QUALITY),block(n::_GET_PED_DAMAGED)}) {
        reset(); const bool isHorse=gate.id==identify(n::_GET_ANIMAL_IS_WILD);
        w=begin(isHorse ? horse : deer); deny(gate);
        CHECK(!w.tick(player,200).ok && !w.loading());
        CHECK(calls(n::DELETE_PED)==1 && !calls(n::SET_PED_AS_NO_LONGER_NEEDED));
        CHECK(calls(n::_RELEASE_META_PED_OUTFIT_REQUEST)==int(!isHorse));
        CHECK(calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==1);
    }
}

void rapidRequests() {
    // No cooldown between distinct confirmations. A pending model request
    // still cannot be replaced, nor can extra ticks repeat the last command.
    reset(); World w;
    Time now=100;
    int created=0;
    for (auto req : {horse,horse,deer,deer,horse}) {
        CHECK(!w.start(req,player,now++).msg && w.loading());
        CHECK(w.start(req,player,now++).msg && !w.start(gun,player,now++).ok);
        CHECK(w.tick(player,now++).ok && !w.loading());
        ++created;
        CHECK(!w.tick(player,now++).msg && calls(n::CREATE_PED)==created);
        CHECK(calls(n::REQUEST_MODEL)==created && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==created);
        CHECK(calls(n::SET_PED_AS_NO_LONGER_NEEDED)==created);
        if (req.type==Kind::Horse) CHECK(sim.wild && sim.health==100);
        else CHECK(!sim.health && sim.quality==2 && !sim.damaged);
    }
    CHECK(calls(n::_SET_ANIMAL_IS_WILD)==3 && calls(n::_RELEASE_META_PED_OUTFIT_REQUEST)==2);
    CHECK(!calls(n::CREATE_PICKUP) && w.start(gun,player,now++).ok);
    // One pending pickup blocks both same and different guns, not animals.
    for (auto req : {horse,deer}) {
        CHECK(!w.start(gun,player,now++).ok && !w.start({Kind::Gun,1},player,now++).ok);
        CHECK(!w.start(req,player,now++).msg && w.tick(player,now++).ok);
        w.maintain(now++);
        CHECK(w.pickup==item && calls(n::CREATE_PED)==++created);
        CHECK(calls(n::CREATE_PICKUP)==1 && !calls(n::REMOVE_PICKUP));
    }
    set(n::HAS_PICKUP_BEEN_COLLECTED,1);
    w.maintain(now++);
    CHECK(!w.pickup && calls(n::REMOVE_PICKUP)==1);

    // A previous successful request must not cache a positive safety check.
    for (auto req : {horse,deer}) {
        reset(); w=begin(req);
        CHECK(w.tick(player,110).ok);
        set(n::GET_MISSION_FLAG,1);
        CHECK(w.start(req,player,111).msg && !w.loading());
        set(n::GET_MISSION_FLAG,0);
        CHECK(!w.start(req,player,112).msg);
        set(n::SAVEGAME_IS_SAVE_PENDING,1);
        CHECK(!w.tick(player,113).ok && !w.loading());
        set(n::SAVEGAME_IS_SAVE_PENDING,0);
        CHECK(!w.start(req,player,114).msg);
        set(n::IS_ANY_PED_NEAR_POINT,1);
        for (int i=0;i<40 && w.loading();++i) CHECK(!w.tick(player,115+i).ok);
        CHECK(!w.loading() && calls(n::CREATE_PED)==1);
        set(n::IS_ANY_PED_NEAR_POINT,0);
        CHECK(!w.start(req,player,156).msg && w.tick(player,157).ok);
        CHECK(calls(n::CREATE_PED)==2 && calls(n::SET_MODEL_AS_NO_LONGER_NEEDED)==4);
    }
}

void pickups() {
    for (auto gate : {block(n::IS_WEAPON_VALID,0),block(n::_IS_PICKUP_TYPE_VALID,0),
            block(n::GET_WEAPON_TYPE_FROM_PICKUP_TYPE,0),block(n::HAS_PED_GOT_WEAPON),
            block(n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID,-1),
            block(n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID),
            block(n::_GET_WEAPON_UNLOCK,42),block(n::DOES_PICKUP_OF_TYPE_EXIST_IN_AREA)}) {
        reset(); deny(gate); World w;
        CHECK(!w.start(gun,player,0).ok && !w.pickup); noSpawn();
    }
    for (int i=0; i<countOf(weapons); ++i) {
        reset(); World w;
        if (!weapons[i].early) {
            CHECK(!w.start({Kind::Gun,i},player,0).ok); noSpawn();
            set(n::_GET_WEAPON_UNLOCK,42u);
            on(n::UNLOCK_IS_UNLOCKED,[]{ CHECK(arg<Hash>(0)==42); reply(1); });
        }
        CHECK(w.start({Kind::Gun,i},player,100).ok && w.pickup==item);
        CHECK(sim.position.y==origin.y+3.5f && !calls(n::CREATE_PED));
        CHECK(!w.start({Kind::Gun,i},player,5000).ok && calls(n::CREATE_PICKUP)==1);
        w.maintain(60099);
        CHECK(w.pickup && !calls(n::REMOVE_PICKUP));
        w.maintain(60100); w.maintain(60101);
        CHECK(!w.pickup && calls(n::REMOVE_PICKUP)==1);
        CHECK(w.start({Kind::Gun,i},player,60102).ok && calls(n::CREATE_PICKUP)==2);
    }
    for (auto gate : {block(n::HAS_PICKUP_BEEN_COLLECTED),block(n::GET_MISSION_FLAG)}) {
        reset(); World w; CHECK(w.start(gun,player,0).ok);
        deny(gate); w.maintain(100); CHECK(!w.pickup && calls(n::REMOVE_PICKUP)==1);
    }
    for (auto gate : {block(n::SAVEGAME_IS_SAVE_PENDING),block(n::IS_PAUSE_MENU_ACTIVE),block(n::IS_SCREEN_FADED_IN,0)}) {
        reset(); World w; CHECK(w.start(gun,player,0).ok);
        deny(gate); w.maintain(60001); CHECK(w.pickup && !calls(n::REMOVE_PICKUP));
        deny({gate.id,int(!gate.deny)});w.maintain(62000);CHECK(!w.pickup && calls(n::REMOVE_PICKUP)==1);
    }
    for (auto gate : {block(n::PLAYER_PED_ID,player+1),block(n::NETWORK_IS_SESSION_ACTIVE),
            block(n::GET_IS_LOADING_SCREEN_ACTIVE),block(n::IS_PLAYER_SWITCH_IN_PROGRESS),
            block(n::_INVENTORY_GET_INVENTORY_ID_FROM_PED,2),block(n::DOES_PICKUP_EXIST,0)}) {
        reset(); World w; CHECK(w.start(gun,player,0).ok);
        deny(gate); w.maintain(60000); CHECK(!w.pickup && !calls(n::REMOVE_PICKUP));
    }
    reset(); World w; CHECK(w.start(gun,player,0).ok);
    set(n::GET_PICKUP_COORDS,origin);
    w.maintain(60000);
    CHECK(!w.pickup && !calls(n::REMOVE_PICKUP));
    // A handle which was never confirmed must not trigger an automatic retry.
    reset(); w={}; set(n::DOES_PICKUP_EXIST,0);
    CHECK(!w.start(gun,player,0).ok);
    w.maintain(1);
    CHECK(!w.pickup && calls(n::CREATE_PICKUP)==1);
    set(n::DOES_PICKUP_EXIST,1);
    CHECK(w.start(gun,player,2).ok && calls(n::CREATE_PICKUP)==2);
    for (bool collected : {false,true}) {
        reset(); w={}; CHECK(w.start(gun,player,100).ok);
        set(n::DOES_PICKUP_EXIST,int(collected));
        set(n::HAS_PICKUP_BEEN_COLLECTED,int(collected));
        w.maintain(101);
        CHECK(!w.pickup && calls(n::REMOVE_PICKUP)==int(collected));
        set(n::DOES_PICKUP_EXIST,1); set(n::HAS_PICKUP_BEEN_COLLECTED,0);
        Time now=102;
        // Re-check the actual inventory, nearby pickups, unlock and story state
        // after both collection and disappearance, before any new placement.
        for (auto gate : {block(n::HAS_PED_GOT_WEAPON),block(n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID),
                block(n::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID,-1),
                block(n::DOES_PICKUP_OF_TYPE_EXIST_IN_AREA),block(n::_GET_WEAPON_UNLOCK,42),
                block(n::GET_MISSION_FLAG),block(n::SAVEGAME_IS_SAVE_PENDING),block(n::NETWORK_IS_IN_SESSION)}) {
            deny(gate);
            CHECK(!w.start(gun,player,now++).ok && !w.pickup && calls(n::CREATE_PICKUP)==1);
            deny({gate.id,0});
        }
        CHECK(w.start(gun,player,now).ok && w.pickup==item && calls(n::CREATE_PICKUP)==2);
    }
}
} // namespace

extern "C" void nativeInit(Slot hash) { sim.id=hash; sim.args.clear(); }
extern "C" void nativePush64(Slot value) { sim.args.push_back(value); }
extern "C" Slot* nativeCall() {
    std::memset(sim.result,0,sizeof sim.result);
    if (sim.probing) return sim.result;
    ++sim.counts[sim.id];
    auto handler=sim.handlers.find(sim.id);
    if (handler==sim.handlers.end()) std::fprintf(stderr,"unexpected native %llx\n",(unsigned long long)sim.id);
    CHECK(handler!=sim.handlers.end());
    handler->second();
    return sim.result;
}
#ifndef FRONTIER_UI_TEST
int main() {
    guards();
    loadingAndTerrain();
    horseSearch();
    interruptHorseSearch();
    horseSafetyAndReports();
    animalsAndRollback();
    rapidRequests();
    pickups();
    for(int i=0;i<countOf(horses);++i) {
        reset();auto w=begin({Kind::Horse,i});
        CHECK(w.tick(player,200).ok && sim.wild && sim.model==key(horses[i].model));
    }
    for(int i=0;i<countOf(animals);++i) {
        reset();auto w=begin({Kind::Carcass,i});
        CHECK(w.tick(player,200).ok && !sim.health && sim.model==key(animals[i].model));
    }
    std::printf("PASS: %d headless world scenarios (mock natives only)\n",scenarios);
}
#endif
