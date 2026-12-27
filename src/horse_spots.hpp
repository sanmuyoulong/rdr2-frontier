#pragma once
#include "catalog.hpp"
#include "natives.hpp"
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace frontier {
struct Result {
    const char* msg{};
    bool ok=false;
    const char* detail=nullptr;
    const char* advice=nullptr;
};
inline bool coordsOK(Vec3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) &&
           std::fabs(v.x)<12000 && std::fabs(v.y)<12000 && v.z>-100 && v.z<3000;
}
inline float sq(float a) {return a*a;}
inline bool nearCamp(Vec3 v) {
    constexpr float sites[][2]={{-111,-21},{678,-1252},{1894,-1864},
        {2275,-751},{2359,1342},{-1352,2442},{-1646,-1376}};
    for(auto& p:sites) if(sq(v.x-p[0])+sq(v.y-p[1])<sq(185))return true;
    return false;
}
namespace spots {
enum Reason { Clear, Bounds, Camp, Interior, Town, NoGround, WaterData, Wet,
              Height, Steep, Road, People, Vehicle, Obstacle, Count };
struct Explanation {const char* shortName; const char* advice;};
inline constexpr Explanation explain[]={
    {"可用",""},
    {"区域受限","请回到大陆上正常开放的野外。"},
    {"营地附近","离营地再远一点，走出营地区域。"},
    {"建筑内部","请远离建筑、棚屋和入口。"},
    {"城镇范围","请到城镇外围的野地。"},
    {"未读取到地面","稍等地形载入，或离开桥面和岩壁。"},
    {"水位数据异常","水位无法确认，稍后再试。"},
    {"水面或浅滩","往干地走几步，避开浅滩和沼泽。"},
    {"地面落差过大","请离开崖边或高台，到低缓地带。"},
    {"坡陡或不平","请避开陡坡、沟坎和大块岩石。"},
    {"道路","请向路旁的开阔地走几步。"},
    {"人或动物靠近","请和人群、动物及原来的马拉开距离。"},
    {"车辆靠近","请远离马车和其他车辆。"},
    {"空间被占用","游戏判定有障碍，请避开树木和围栏。"}
};
static_assert(countOf(explain)==Count);

inline Reason zone(Vec3 v){
    if(!coordsOK(v) || (v.x>=0.f && v.y<=-4096.f))return Bounds;
    if(nearCamp(v))return Camp;
    if(n::GET_INTERIOR_AT_COORDS(v.x,v.y,v.z)!=0)return Interior;
    if(n::_GET_MAP_ZONE_AT_COORDS(v.x,v.y,v.z,1)!=0)return Town;
    return Clear;
}
// Always require actual ground. A failed probe is retried from higher up.
// No teleport, world streaming changes, ped edits or ground-height guesses.
inline Reason surface(Vec3& v,float ref,float limit,Reason excess) {
    if(!coordsOK(v))return Bounds;
    alignas(8) float z=-9999, water=-9999;
    bool valid=false;
    for(float up:{6.f,24.f}) {
        z=-9999;
        if(n::GET_GROUND_Z_FOR_3D_COORD(v.x,v.y,ref+up,&z,false) &&
           std::isfinite(z) && z>-100.f && z<3000.f){valid=true;break;}
    }
    if(!valid)return NoGround;
    if(std::fabs(z-ref)>limit)return excess;
    if(n::GET_WATER_HEIGHT_NO_WAVES(v.x,v.y,z+1.f,&water)) {
        if(!std::isfinite(water) || water==-9999)return WaterData;
        if(water>=z-.2f)return Wet;
    }
    v.z=z;
    return Clear;
}
struct Axis {
    float x,y;
    Vec3 offset(Vec3 v,float forward,float right)const {
        return {v.x+x*forward+y*right,v.y+y*forward-x*right,v.z};
    }
};
inline Axis axis(float heading) {
    const float rad=heading*.01745329251994329577f;
    return {-std::sin(rad),std::cos(rad)};
}
inline Reason check(Vec3& v,float groundZ,float distance,Axis facing) {
    const float limit=std::fmin(4.5f,.38f*distance+.25f);
    if(auto r=surface(v,groundZ,limit,Height))return r;
    if(auto r=zone(v))return r;
    if(n::IS_POINT_ON_ROAD(v.x,v.y,v.z,0))return Road;
    if(n::IS_ANY_PED_NEAR_POINT(v.x,v.y,v.z,2.8f))return People;
    if(n::IS_ANY_VEHICLE_NEAR_POINT(v.x,v.y,v.z,3.1f))return Vehicle;

    // Check the horse's footprint, including the corners. Allow a gentle
    // continuous grade, while rejecting drops and a wet or missing edge.
    constexpr float points[][2]={{1.65f,0},{-1.65f,0},{0,1.1f},{0,-1.1f},
                                 {1.25f,.8f},{1.25f,-.8f},{-1.25f,.8f},{-1.25f,-.8f}};
    for(auto& step:points) {
        Vec3 edge=facing.offset(v,step[0],step[1]);
        float reach=std::sqrt(sq(step[0])+sq(step[1]));
        if(auto r=surface(edge,v.z,.38f*reach+.04f,Steep))return r;
    }
    // Use overlapping clearances along the body instead of a single large
    // sphere extending below the ground plane. Test in the actual spawn heading.
    for(float f:{0.f, .88f, -.88f}) {
        Vec3 body=facing.offset(v,f,0.f);
        if(n::IS_POSITION_OCCUPIED(body.x,body.y,body.z+1.15f,.85f,
                                   false,true,true,true,false,0,false))return Obstacle;
    }
    v.z+=.35f;
    return Clear;
}

struct Search {
    static constexpr int distances[]={10,6,13,16};
    // Positive angles turn left. Interleave both sides before searching behind.
    static constexpr int directions[]={0,1,-1,2,-2,3,-3,4,-4,5,-5,6,-6,7,-7,8};
    static constexpr int total=countOf(distances)*countOf(directions);
    static constexpr int perFrame=4;
    int tested=0, rejected[Count]{};
    Vec3 feet{};
    float heading=0;
    bool initialized=false;
    // These strings live in World, not in a load request released on completion.
    char title[100]{}, summary[100]{};

    Result failure() {
        int first=0,second=0,kinds=0;
        for(int i=1;i<Count;++i) {
            if(!rejected[i])continue;
            ++kinds;
            if(rejected[i]>rejected[first]){second=first;first=i;}
            else if(rejected[i]>rejected[second])second=i;
        }
        std::snprintf(title,sizeof title,"未找到安全落点，已检查 %d 处",tested);
        if(second)std::snprintf(summary,sizeof summary,"%s%s %d 处，%s %d 处",
            kinds>2?"主要原因  ":"",explain[first].shortName,rejected[first],
            explain[second].shortName,rejected[second]);
        else std::snprintf(summary,sizeof summary,"%s %d 处",explain[first].shortName,rejected[first]);
        return {title,false,summary,explain[first].advice};
    }
    Result step(int ped,Vec3& out) {
        const Vec3 player=n::GET_ENTITY_COORDS(ped,true,true);
        const float nowHeading=n::GET_ENTITY_HEADING(ped);
        if(!coordsOK(player) || !std::isfinite(nowHeading))return {"角色位置或朝向异常，已取消"};
        if(!initialized){
            feet=player;
            if(auto reason=surface(feet,player.z,2.5f,Height))
                return {"脚下地面无法确认",false,explain[reason].shortName,explain[reason].advice};
            heading=nowHeading;
            initialized=true;
        }
        const auto facing=axis(nowHeading),initial=axis(heading);
        if(sq(player.x-feet.x)+sq(player.y-feet.y)>.36f || std::fabs(player.z-feet.z)>2.5f ||
           facing.x*initial.x+facing.y*initial.y<.9659f)
            return {"站位或朝向已变，请站稳后重试"};
        for(int i=0;i<perFrame && tested<total;++i) {
            const int dir=directions[tested/countOf(distances)];
            const int meters=distances[tested%countOf(distances)];
            ++tested;
            Vec3 v=axis(heading+dir*22.5f).offset(feet,float(meters),0.f);
            const Reason reason=check(v,feet.z,float(meters),facing);
            if(reason!=Clear){++rejected[reason];continue;}
            constexpr const char* labels[]={"正前方","左前方","左前方","左前方","左侧","左后方","左后方","左后方","正后方",
                                           "右后方","右后方","右后方","右侧","右前方","右前方","右前方"};
            std::snprintf(title,sizeof title,"野马在你%s约 %d 米处",labels[(dir+16)%16],meters);
            out=v;
            return {title,true,"请慢慢靠近，自行安抚和驯服。"};
        }
        return tested<total?Result{}:failure();
    }
};
} // namespace spots
inline bool wilderness(Vec3 v){return spots::zone(v)==spots::Clear;}
} // namespace frontier
