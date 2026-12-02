#pragma once

#include "games/call_of_juarez/body_adapter.hpp"
#include "runtime/vr_math.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace cojvr::games::call_of_juarez {

struct PhysicalWalkLocalFrame {
    runtime::Vec3 translation{};
    runtime::Quaternion rotation{};
};
using PhysicalWalkLocals = std::array<PhysicalWalkLocalFrame,8>;
using PhysicalWalkWorlds = std::array<ElementWorldBasisTarget,9>;

inline runtime::Quaternion BlendPhysicalWalkRotation(runtime::Quaternion a,
    runtime::Quaternion b,float t) noexcept {
    if(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0.F)b={-b.x,-b.y,-b.z,-b.w};
    return runtime::NormalizeQuaternion({std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),
        std::lerp(a.z,b.z,t),std::lerp(a.w,b.w,t)});
}

inline PhysicalWalkLocalFrame BlendPhysicalWalkLocal(const PhysicalWalkLocalFrame& a,
    const PhysicalWalkLocalFrame& b,float t) noexcept {
    return {{std::lerp(a.translation.x,b.translation.x,t),std::lerp(a.translation.y,b.translation.y,t),
        std::lerp(a.translation.z,b.translation.z,t)},BlendPhysicalWalkRotation(a.rotation,b.rotation,t)};
}

inline PhysicalWalkLocals BlendPhysicalWalkLocals(const PhysicalWalkLocals& a,
    const PhysicalWalkLocals& b,float t) noexcept {
    PhysicalWalkLocals result{};
    for(std::size_t i=0;i<result.size();++i)result[i]=BlendPhysicalWalkLocal(a[i],b[i],t);
    return result;
}

class PhysicalWalkTable {
public:
    static constexpr std::size_t samples=64;
    static constexpr std::string_view header="COJWLK1\n5eb6ec4856e53226dfabad929522706a21f02d428923a8c9c38804cc2cf11a94";
    bool Load(const std::filesystem::path& path) noexcept {
        loaded_=false;
        try {
            std::ifstream input(path,std::ios::binary|std::ios::ate);
            constexpr auto bytes=header.size()+2*4*samples*8*7*sizeof(float);
            if(!input||input.tellg()!=static_cast<std::streamoff>(bytes))return false;
            input.seekg(0);
            std::array<char,header.size()> magic{};
            if(!input.read(magic.data(),magic.size())||std::string_view(magic.data(),magic.size())!=header)return false;
            for(auto& model:models_)for(auto& track:model)for(auto& pose:track)for(auto& leg:pose){
                std::array<float,7> v{};
                if(!input.read(reinterpret_cast<char*>(v.data()),sizeof(v))||
                    !std::all_of(v.begin(),v.end(),[](float x){return std::isfinite(x);})||
                    std::hypot(v[0],v[1],v[2])>200.F||
                    std::fabs(v[3]*v[3]+v[4]*v[4]+v[5]*v[5]+v[6]*v[6]-1.F)>.002F)return false;
                leg={{v[0],v[1],v[2]},{v[3],v[4],v[5],v[6]}};
            }
            loaded_=true;
            return true;
        }catch(...){return false;}
    }
    bool Sample(std::size_t model,std::size_t direction,double phase,PhysicalWalkLocals& result) const noexcept {
        if(!loaded_||model>=models_.size()||direction>=4||!std::isfinite(phase)||phase<0||phase>=1)return false;
        const double index=phase*samples;
        const auto first=static_cast<std::size_t>(index)%samples;
        const auto second=(first+1)%samples;
        result=BlendPhysicalWalkLocals(models_[model][direction][first],models_[model][direction][second],
            static_cast<float>(index-std::floor(index)));
        return true;
    }
private:
    using Track=std::array<PhysicalWalkLocals,samples>;
    std::array<std::array<Track,4>,2> models_{};
    bool loaded_=false;
};

inline runtime::Vec3 PhysicalWalkCross(runtime::Vec3 a,runtime::Vec3 b) noexcept {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline float PhysicalWalkDot(runtime::Vec3 a,runtime::Vec3 b) noexcept {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}

// Original ChromeEngine leg transforms use row-major local * parent_world.
// The element API returns native up/forward and a rigid frame, with +X=up x forward.
inline bool BuildPhysicalWalkWorlds(const PhysicalWalkWorlds& natural,const PhysicalWalkLocals& authored,
    float weight,PhysicalWalkWorlds& result) noexcept {
    if(!std::isfinite(weight)||weight<0||weight>1)return false;
    constexpr std::array<std::size_t,8> parents{0,1,2,3,0,5,6,7};
    result[0]=natural[0];
    for(std::size_t i=0;i<authored.size();++i){
        const auto& parent=natural[parents[i]];
        const auto& child=natural[i+1];
        if(!parent.valid||!child.valid)return false;
        const auto parent_x=PhysicalWalkCross(parent.up,parent.forward);
        const auto child_x=PhysicalWalkCross(child.up,child.forward);
        const auto into_parent=[&](runtime::Vec3 v){return runtime::Vec3{
            PhysicalWalkDot(v,parent_x),PhysicalWalkDot(v,parent.up),PhysicalWalkDot(v,parent.forward)};};
        const auto x=into_parent(child_x),y=into_parent(child.up),z=into_parent(child.forward);
        const auto t=into_parent({child.position.x-parent.position.x,child.position.y-parent.position.y,
            child.position.z-parent.position.z});
        const auto local=runtime::PoseFromRigidTransform3x4({x.x,x.y,x.z,t.x,y.x,y.y,y.z,t.y,z.x,z.y,z.z,t.z});
        if(!local.orientation_valid||!local.position_valid)return false;
        const auto blended=BlendPhysicalWalkLocal({local.position,local.orientation},authored[i],weight);
        const auto& target_parent=result[parents[i]];
        const auto target_x=PhysicalWalkCross(target_parent.up,target_parent.forward);
        const auto to_world=[&](runtime::Vec3 v){return runtime::Vec3{
            v.x*target_x.x+v.y*target_parent.up.x+v.z*target_parent.forward.x,
            v.x*target_x.y+v.y*target_parent.up.y+v.z*target_parent.forward.y,
            v.x*target_x.z+v.y*target_parent.up.z+v.z*target_parent.forward.z};};
        // RotateVector returns columns; conjugation obtains the native matrix rows.
        const auto q=blended.rotation;
        const runtime::Quaternion inverse{-q.x,-q.y,-q.z,q.w};
        const auto p=to_world(blended.translation);
        result[i+1]={{p.x+target_parent.position.x,p.y+target_parent.position.y,p.z+target_parent.position.z},
            to_world(runtime::RotateVector(inverse,{0,1,0})),
            to_world(runtime::RotateVector(inverse,{0,0,1})),true};
    }
    return true;
}

} // namespace cojvr::games::call_of_juarez
