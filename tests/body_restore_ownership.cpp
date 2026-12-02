// Compile the actual render-hook restoration blocks and bridge; only the JNI/native
// boundary is simulated. Removing owner quarantine or failure retention must fail.
#include <windows.h>
#undef near
#undef far
#include <algorithm>
#include <array>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#include <span>
#define private public
#include "games/call_of_juarez/java_player_bridge.hpp"
#undef private
#include "../src/games/call_of_juarez/java_player_bridge.cpp"
#include "../src/games/call_of_juarez/camera_probe.cpp"

using namespace cojvr::games::call_of_juarez;
namespace {
struct Vector { float v[3]{}; };
struct Actor { JavaPlayerPosition position{}; std::array<ElementWorldBasisTarget,32> frames{}; int refs=0; } old_actor,new_actor;
int type,vector_type,exception;
void* env_table[180]{};void** env_holder=env_table;
void* vm_table[8]{};void** vm_holder=vm_table;
bool pending=false,fail_write=false,fail_read=false,fail_position=false,wrong_readback=false;
bool alias_lower_body_element=false, fail_element_name=false;
bool propagate_leg_parent=false;
std::vector<int> leg_write_order;
int lower_body_name_reads=0;
int campaign_module;
Actor* campaign_player=&old_actor;
int writes=0,fail_write_at=-1;
int failures=0;
int natural_renders=0;
bool mounted=false,mounted_fault=false,replace_during_mount_observation=false;
bool using_cannon=false,cannon_fault=false;
int cannon,cannon_controller;
int actor_turns=0;
void __fastcall Natural(void*,void*,void*){++natural_renders;}
void Check(bool ok,const char* why){if(!ok){std::cerr<<"FAIL "<<why<<'\n';++failures;}}
void* Id(int i){return reinterpret_cast<void*>(static_cast<std::uintptr_t>(i));}
std::int32_t __stdcall Env(void*,void** env,std::int32_t){*env=&env_holder;return 0;}
void* __stdcall Exception(void*){return pending?&exception:nullptr;}
void __stdcall Clear(void*){pending=false;}
void __stdcall Drop(void*,void* p){if(p!=&type&&p!=&exception&&p!=&old_actor&&p!=&new_actor&&p!=&cannon&&p!=&cannon_controller&&p!=&campaign_module)delete static_cast<Vector*>(p);}
void* __stdcall Global(void*,void* p){if(p==&old_actor||p==&new_actor)++static_cast<Actor*>(p)->refs;return p;}
void __stdcall DeleteGlobal(void*,void* p){if(p==&old_actor||p==&new_actor)--static_cast<Actor*>(p)->refs;}
void* __stdcall Class(void*,void*){return &type;}
void* __stdcall Field(void*,void*,const char*,const char*){return nullptr;}
void* __stdcall Method(void*,void*,const char* name,const char*){
    if(!std::strcmp(name,"GetPositionVectorVolatile"))return Id(10);
    if(!std::strcmp(name,"FromUpForwardPosElementWorld"))return Id(11);
    if(!std::strcmp(name,"GetElementPos"))return Id(12);
    if(!std::strcmp(name,"GetElementLeftVector"))return Id(13);
    if(!std::strcmp(name,"GetElementUpVector"))return Id(14);
    if(!std::strcmp(name,"GetBoneJointPos"))return Id(15);
    if(!std::strcmp(name,"IsRidingHorse"))return Id(16);
    if(!std::strcmp(name,"IsUsingCannon"))return Id(18);
    if(!std::strcmp(name,"GetCannon"))return Id(19);
    if(!std::strcmp(name,"GetThisID"))return Id(20);
    if(!std::strcmp(name,"IsNotAlive"))return Id(21);
    if(!std::strcmp(name,"GetMainPlayer"))return Id(23);
    return Id(99);
}
void* __stdcall New(void*,void*,void*,const void*){return new Vector;}
void* __stdcall Name(void*,const char* name) {
    if (fail_element_name) { pending=true; return nullptr; }
    constexpr std::array names{
        "Bip01 Pelvis", "Bip01 L Thigh", "Bip01 L Calf", "Bip01 L Foot", "Bip01 L Toe0",
        "Bip01 R Thigh", "Bip01 R Calf", "Bip01 R Foot", "Bip01 R Toe0",
    };
    const auto match = std::find_if(names.begin(), names.end(),
        [name](const char* expected) { return std::strcmp(name, expected) == 0; });
    const auto index = match - names.begin();
    return new Vector{{match==names.end() ? -1.F : static_cast<float>(index),0,0}};
}
float __stdcall Float(void*,void* obj,void* field){return static_cast<Vector*>(obj)->v[reinterpret_cast<std::uintptr_t>(field)-1];}
void __stdcall SetFloat(void*,void* obj,void* field,float value){static_cast<Vector*>(obj)->v[reinterpret_cast<std::uintptr_t>(field)-1]=value;}
void* __stdcall Object(void*,void*,void*){return nullptr;}
void __stdcall SetObject(void*,void*,void*,void*){}
// JNI jvalue occupies eight bytes on x86.
union JArg {void* l;std::int32_t i;float f;double d;std::int64_t j;};
void* __stdcall CallObject(void*,void* obj,void* method,const JArg*){
    if(method==Id(23))return obj==&campaign_module?campaign_player:nullptr;
    if(method==Id(19)){
        if(cannon_fault){pending=true;return nullptr;}
        return obj==&cannon?static_cast<void*>(&cannon_controller):using_cannon?static_cast<void*>(&cannon):nullptr;
    }
    if(fail_position){pending=true;return nullptr;}
    const auto p=static_cast<Actor*>(obj)->position;return new Vector{{p.x,p.y,p.z}};
}
void* __stdcall StaticObject(void*,void*,void* field){return field==Id(24)?&campaign_module:nullptr;}
std::uint8_t __stdcall IsInstance(void*,void* object,void*){return object==&campaign_module;}
std::uint8_t __stdcall Boolean(void*,void* obj,void* method,const JArg* args){
    if(method==Id(18)){if(cannon_fault)pending=true;return using_cannon;}
    if(method==Id(21))return 0;
    if(method==Id(16)){
        if(mounted_fault)pending=true;
        if(replace_during_mount_observation)g_java_player_bridge.being_generation_=8;
        return mounted?1:0;
    }
    if(fail_read){pending=true;return 0;}
    auto& frame=static_cast<Actor*>(obj)->frames[args[0].i];
    auto v=frame.position;
    if(method==Id(15)) {
        const int bone=args[0].i;
        const int element=bone==7?1:bone==8?2:bone==10?4:0;
        v=static_cast<Actor*>(obj)->frames[element].position;
    }
    if(method==Id(13))v={1,0,0};
    if(method==Id(14))v=frame.up;
    if(wrong_readback&&method==Id(12))v.x+=10;
    auto* out=static_cast<Vector*>(args[1].l);*out={{v.x,v.y,v.z}};return 1;
}
std::uint8_t __stdcall Same(void*,void* a,void* b){return a==b;}
std::int32_t __stdcall IntMethod(void*,void*,void* method,const JArg* args){
    if(method==Id(22)){
        ++lower_body_name_reads;
        const auto index=static_cast<int>(static_cast<Vector*>(args[0].l)->v[0]);
        return alias_lower_body_element && index==2 ? 1 : index;
    }
    Check(method==Id(20),"unexpected cannon ID method");
    return 0x1abcd;
}
void __stdcall CallVoid(void*,void* obj,void* method,const JArg* args){
    if(method==Id(17)){++actor_turns;return;}
    if(method!=Id(11))return;
    if(fail_write||++writes==fail_write_at){pending=true;return;}
    auto& frames=static_cast<Actor*>(obj)->frames;
    auto& frame=frames[args[0].i];
    const auto vec=[](void* p){auto* v=static_cast<Vector*>(p);return cojvr::runtime::Vec3{v->v[0],v->v[1],v->v[2]};};
    if(propagate_leg_parent&&args[0].i>=0&&args[0].i<=8){
        const auto next=vec(args[3].l);const int element=args[0].i;
        if(element)leg_write_order.push_back(element);
        // Model a parent setter invalidating/re-evaluating its descendants.
        const int end=element==0?8:element<=4?4:8;
        for(int i=element+1;i<=end;++i){
            frames[i].position.x+=next.x-frame.position.x;
            frames[i].position.y+=next.y-frame.position.y;
            frames[i].position.z+=next.z-frame.position.z;
        }
    }
    frame.up=vec(args[1].l);frame.forward=vec(args[2].l);frame.position=vec(args[3].l);frame.valid=true;
}
void Bind(){
    env_table[15]=(void*)&Exception;env_table[17]=(void*)&Clear;env_table[21]=(void*)&Global;env_table[22]=(void*)&DeleteGlobal;
    env_table[23]=(void*)&Drop;env_table[30]=(void*)&New;env_table[31]=(void*)&Class;env_table[33]=(void*)&Method;
    env_table[36]=(void*)&CallObject;env_table[39]=(void*)&Boolean;env_table[63]=(void*)&CallVoid;
    env_table[24]=(void*)&Same;env_table[51]=(void*)&IntMethod;
    env_table[32]=(void*)&IsInstance;env_table[145]=(void*)&StaticObject;env_table[167]=(void*)&Name;
    env_table[94]=(void*)&Field;env_table[95]=(void*)&Object;env_table[102]=(void*)&Float;env_table[104]=(void*)&SetObject;env_table[111]=(void*)&SetFloat;
    vm_table[6]=(void*)&Env;
    auto& b=g_java_player_bridge;b.vm_=&vm_holder;b.being_=&old_actor;b.being_generation_=7;old_actor.refs=1;
    b.vector_class_=&vector_type;b.vector_constructor_=Id(99);b.vector_x_field_=Id(1);b.vector_y_field_=Id(2);b.vector_z_field_=Id(3);
    b.get_position_vector_method_=Id(10);b.set_element_world_basis_method_=Id(11);b.element_world_basis_lookup_attempted_=true;
    b.get_element_position_method_=Id(12);b.get_element_left_method_=Id(13);b.get_element_up_method_=Id(14);b.element_world_read_lookup_attempted_=true;
    b.get_bone_joint_method_=Id(15);b.get_bone_direction_method_=Id(13);b.get_bone_perpendicular_method_=Id(14);b.bone_read_lookup_attempted_=true;
    b.get_element_id_method_=Id(22);b.hide_element_method_=Id(99);b.unhide_element_method_=Id(99);
    b.is_element_hidden_method_=Id(99);b.element_visibility_lookup_attempted_=true;
    b.lawman_game_class_=&type;b.lawman_module_single_class_=&type;b.active_game_module_field_=Id(24);
    for(auto* actor:{&old_actor,&new_actor})for(auto& f:actor->frames)f={{0,0,0},{0,1,0},{0,0,1},true};
}
void CheckLowerBodyRenderProbe(){
    auto& b=g_java_player_bridge;
    CameraStereoFrameSample sample{};
    sample.hmd_pose.sequence=5;sample.render_device_identity=100;sample.render_device_generation=3;
    Check(!BeginLowerBodyRenderProbe(false,sample,90,7).being_generation && !lower_body_name_reads,
        "disabled movement trace queried the mesh");
    sample.render_device_generation=0;
    Check(!BeginLowerBodyRenderProbe(true,sample,90,7).being_generation && !lower_body_name_reads,
        "missing renderer generation queried the mesh");
    sample.render_device_generation=3;
    Check(!BeginLowerBodyRenderProbe(true,sample,90,6).being_generation && !lower_body_name_reads,
        "gameplay eligibility from a prior actor queried the replacement mesh");
    fail_element_name=true;
    Check(!BeginLowerBodyRenderProbe(true,sample,90,7).being_generation && !pending,
        "failed NewStringUTF left a pending exception on the render thread");
    fail_element_name=false;
    alias_lower_body_element=true;
    Check(!BeginLowerBodyRenderProbe(true,sample,90,7).being_generation,
        "aliased lower-body element was admitted");
    alias_lower_body_element=false;
    const auto probe=BeginLowerBodyRenderProbe(true,sample,450,7);
    Check(probe.being_generation==7 && probe.elements[0]==0 && probe.elements.back()==8,
        "did not bind all named lower-body elements to the same actor");
    for (std::uint64_t frame=451; frame<=453; ++frame) {
        Check(BeginLowerBodyRenderProbe(true,sample,frame,7).being_generation==7,
            "lower-body trace missed a consecutive frame in its observation burst");
    }
    const auto burst_lookups=lower_body_name_reads;
    Check(!BeginLowerBodyRenderProbe(true,sample,454,7).being_generation &&
        !BeginLowerBodyRenderProbe(true,sample,540,7).being_generation &&
        lower_body_name_reads==burst_lookups,
        "lower-body trace exceeded its four-frame observation burst");
    old_actor.frames[8].position.x=10;
    auto before=ReadLowerBodyRenderFrames(probe);
    old_actor.frames[8].position.x=13;
    auto after=ReadLowerBodyRenderFrames(probe);
    Check(before && after && before->back().position.x==10 && after->back().position.x==13 && !writes,
        "probe missed an independent toe observation or wrote the body");
    static std::string result, detail;
    g_event_callback=[](const char* event, const char* status, const char* payload) noexcept {
        if (std::strcmp(event,"body_lower_render_probe")!=0) return;
        try { result=status; detail=payload; } catch (...) {}
    };
    ObserveLowerBodyRenderProbe(probe,sample,450,"right_view_returned");
    Check(result=="observed" && detail.find("frame_sequence=450;pose_sequence=5;")==0 &&
        detail.find(";being_generation=7;stage=right_view_returned;read_only=true;")!=std::string::npos &&
        std::count(detail.begin(),detail.end(),'|')==8,
        "probe log lost frame identity, stage or a leg element");
    fail_read=true;
    Check(!ReadLowerBodyRenderFrames(probe) && !pending,"probe admitted a partial frame or leaked an exception");
    ObserveLowerBodyRenderProbe(probe,sample,450,"post_body_restore",true);
    Check(result=="unavailable" && detail.find(";pelvis_and_legs=")==std::string::npos &&
        detail.find(";stage=post_body_restore;read_only=true;body_restore_faulted=1")!=std::string::npos,
        "failed sample logged a partial pose");
    fail_read=false;
    g_event_callback=nullptr;
    Check(b.RetainBodyRestoreOwner(7),"could not arm the restoration lease for the observer test");
    campaign_player=&new_actor;
    Check(!ReadLowerBodyRenderFrames(probe) && b.being_==&old_actor && b.being_generation_==7 &&
        b.body_restore_owner_count_==1 && old_actor.refs==1 && !new_actor.refs,
        "active campaign replacement was accepted or observation changed the retained restore owner");
    campaign_player=&old_actor;
    Check(b.ReleaseBodyRestoreOwner(7),"probe altered the outstanding restore lease");
    b.being_generation_=8;
    Check(!ReadLowerBodyRenderFrames(probe),"probe paired a replacement actor generation");
    g_lower_body_render_probe_budget=0;
    const auto lookups=lower_body_name_reads;
    Check(!BeginLowerBodyRenderProbe(true,sample,810,8).being_generation && lower_body_name_reads==lookups,
        "exhausted movement trace queried the mesh");
}
void MountedYaw(){
    auto& b=g_java_player_bridge;b.rotate_horizontally_method_=Id(17);
    PlayerBodyPositionUpdate update{};update.actor_yaw_update_valid=true;
    update.actor_yaw_generation=7;update.pending_actor_yaw_delta_degrees=25;
    update.pending_actor_yaw_target_degrees=35;
    g_body_yaw_owned=true;g_body_yaw_generation=7;g_body_owned_yaw_degrees=10;
    mounted=true;CommitBodyYawOwnership(update,1);
    Check(actor_turns==0&&g_body_owned_yaw_degrees==10,
        "late mount allowed HMD body-follow to rotate the rider or consume camera compensation");
    mounted=false;mounted_fault=true;CommitBodyYawOwnership(update,2);
    Check(actor_turns==0&&g_body_owned_yaw_degrees==10&&!pending,
        "unknown mount owner allowed HMD actor yaw or leaked JNI exception");
    mounted_fault=false;update.actor_yaw_generation=8;CommitBodyYawOwnership(update,3);
    Check(actor_turns==0&&g_body_yaw_generation==7,
        "body yaw mutated a replacement actor generation");
    update.actor_yaw_generation=7;replace_during_mount_observation=true;
    CommitBodyYawOwnership(update,4);
    Check(actor_turns==0&&g_body_yaw_generation==7,
        "actor replacement during mount observation escaped the commit guard");
    replace_during_mount_observation=false;b.being_generation_=7;
    using_cannon=true;CommitBodyYawOwnership(update,4);
    Check(actor_turns==0&&g_body_owned_yaw_degrees==10,"Cannon was steered by automatic HMD body following");
    using_cannon=false;cannon_fault=true;CommitBodyYawOwnership(update,4);
    Check(actor_turns==0&&g_body_owned_yaw_degrees==10&&!pending,"unknown Cannon ownership admitted body yaw or leaked exception");
    cannon_fault=false;
    update.actor_yaw_generation=7;CommitBodyYawOwnership(update,4);
    Check(actor_turns==1&&g_body_owned_yaw_degrees==35,
        "verified on-foot body-follow failed after dismount");
    update.actor_yaw_update_valid=false;CommitBodyYawOwnership(update,5);
    Check(actor_turns==1,"cancelled yaw update reached native rotation");
    mounted=true;
    Check(b.TryRotateHorizontally(5,nullptr)&&actor_turns==2,
        "mounted HMD guard disabled the explicit rider-look/native callback route");
}
void MountedTraceEntry(){
    g_mounted_trace_budget={};
    for(std::uint64_t i=1;i<=2048;++i)
        Check(g_mounted_trace_budget.Admit(true,true,i,i*100000),"could not exhaust mounted trace fixture");
    g_command={};g_command.movement_trace_enabled=false;
    g_next_control_poll=std::numeric_limits<ULONGLONG>::max();
    g_original_render_view=reinterpret_cast<RenderViewFn>(&Natural);
    HookRenderViewImpl(nullptr,nullptr,nullptr);
    Check(!g_mounted_trace_budget.exhausted()&&g_mounted_trace_budget.attempts()==0,
        "tracking-disabled render return failed to process trace disable");
    g_command.movement_trace_enabled=true;
    HookRenderViewImpl(nullptr,nullptr,nullptr);
    Check(g_mounted_trace_budget.attempts()==0&&g_mounted_trace_budget.Admit(true,true,1,100000),
        "tracking-disabled render consumed or retained old mounted diagnostic budget");
    ShutdownCameraProbe();
    Check(g_mounted_trace_budget.attempts()==0,"camera shutdown retained mounted diagnostic interval");
}
void MountedPlayerReference(){
    auto& b=g_java_player_bridge;
    g_body_yaw_owned=true;g_body_yaw_generation=7;g_body_owned_yaw_degrees=30;
    CameraRenderStateSnapshot natural{};
    const std::array<float,16> matrix{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    std::memcpy(natural.source_world.data(),matrix.data(),sizeof(matrix));
    cojvr::runtime::Pose head{{.2F,1.7F,.1F},{},true,true};
    auto hand=head;hand.position={.4F,1.3F,-.3F};
    const auto sample=[&](int frame){
        bool riding=false;
        const bool known=b.TryObserveMounted(riding);
        const auto camera_yaw=BuildBodyYawOwnershipUpdate(head,g_body_owned_yaw_degrees,
            g_body_yaw_owned&&g_body_yaw_generation==b.being_generation(),false,known&&!riding);
        Check(camera_yaw.valid&&!camera_yaw.actor_update_allowed,
            "mounted/unknown reference admitted automatic body yaw");
        const auto basis=BuildTrackingReferenceBasis({0,0,1},{0,1,0},camera_yaw.camera_compensation_degrees);
        const cojvr::runtime::Vec3 right{basis.right.x,basis.right.y,basis.right.z},
            up{basis.up.x,basis.up.y,basis.up.z},forward{basis.forward.x,basis.forward.y,basis.forward.z};
        bool origin_valid=false,offset_valid=false;
        const auto expected_origin=BuildTrackedAimOrigin({},right,up,forward,
            head.position,hand.position,0,100,origin_valid);
        const auto expected_offset=BuildCoJVisualBodyOffset(head.position,right,forward,100,offset_valid);
        ControllerAimFrameObservation aim{};
        UpdateControllerAim(natural,head,0,hand,hand,hand,hand,true,frame,aim);
        const auto near=[](cojvr::runtime::Vec3 a,cojvr::runtime::Vec3 c){
            return std::fabs(a.x-c.x)<.001F&&std::fabs(a.y-c.y)<.001F&&std::fabs(a.z-c.z)<.001F;};
        Check(origin_valid&&aim.right_origin_valid&&near(aim.right_origin,expected_origin),
            "mounted replacement aim used a different yaw reference than the camera");
        auto& tx=g_room_scale_body_offset;tx={};tx.being_generation=b.being_generation();
        tx.pelvis_element=12;tx.model_observed=true;
        Check(ApplyRoomScaleBodyOffset(natural,head,frame,nullptr)&&offset_valid&&
            near(tx.applied_world_offset,expected_offset),
            "mounted replacement pelvis used a different yaw reference than the camera");
        Check(RestoreRoomScaleBodyOffset(frame,"reference_fixture"),"reference fixture pelvis restore failed");
        PlayerBodyPositionUpdate update{};update.actor_yaw_update_valid=camera_yaw.actor_update_allowed;
        update.actor_yaw_generation=b.being_generation();
        update.pending_actor_yaw_delta_degrees=camera_yaw.actor_delta_degrees;
        CommitBodyYawOwnership(update,frame);
        Check(actor_turns==0,"mounted/unknown reference sample rotated the native actor");
    };
    mounted=true;sample(1); // A same-generation frozen reference must survive.
    Check(b.ResolveBeingMethods(&env_holder,&new_actor,nullptr)&&b.being_generation()!=7,
        "reference fixture did not replace the player through the production bridge");
    // Rebind only the simulated native element access cleared by replacement.
    b.set_element_world_basis_method_=Id(11);b.element_world_basis_lookup_attempted_=true;
    b.get_element_position_method_=Id(12);b.get_element_left_method_=Id(13);b.get_element_up_method_=Id(14);
    b.element_world_read_lookup_attempted_=true;
    sample(2);sample(3);
    mounted_fault=true;sample(4);sample(5);mounted_fault=false;
    Check(g_body_owned_yaw_degrees==30&&g_body_yaw_generation==7,
        "reference validation consumed another actor's yaw instead of rejecting it locally");
}
void LowerBodyRestore(){
    auto& b=g_java_player_bridge;
    auto& pelvis=g_room_scale_body_offset;
    pelvis={};pelvis.active=true;pelvis.being_generation=7;pelvis.pelvis_element=0;
    pelvis.natural_up={0,1,0};pelvis.natural_forward={0,0,1};
    pelvis.applied_world_offset={0,0,10};
    Check(b.RetainBodyRestoreOwner(7),"retain outer pelvis owner");
    LowerBodyRenderProbe probe{};probe.being_generation=7;
    LowerBodyLegFrames targets{};
    for(std::size_t i=0;i<probe.elements.size();++i){
        probe.elements[i]=static_cast<int>(i);
        old_actor.frames[i].position={static_cast<float>(i),0,10};
        if(i){targets[i-1]=old_actor.frames[i];targets[i-1].position.z=15;}
    }
    auto invalid=targets;invalid[2].up={0,0,0};
    const int initial_writes=writes;
    Check(!ApplyLowerBodyRenderPose(probe,invalid)&&writes==initial_writes&&b.body_restore_owner_count_==1,
        "invalid target changed leg ownership or native state");
    auto alias=probe;alias.elements[8]=alias.elements[0];
    Check(!ApplyLowerBodyRenderPose(alias,targets)&&writes==initial_writes,
        "leg writer admitted a duplicate pelvis ID");
    propagate_leg_parent=true;
    Check(ApplyLowerBodyRenderPose(probe,targets)&&g_lower_body_pose.active&&b.body_restore_owner_count_==2,
        "leg writer did not retain the nested transaction");
    Check(leg_write_order==std::vector<int>{1,2,3,4,5,6,7,8},"leg apply did not write parent before child");
    for(int i=1;i<=8;++i)Check(old_actor.frames[i].position.z==15,"leg pose was incomplete");
    fail_write=true;
    Check(!RestoreRoomScaleBodyOffset(1,"leg_failure")&&pelvis.active&&g_lower_body_pose.active&&b.body_restore_owner_count_==2,
        "failed inner restore retired the outer pelvis or lost the leg preimage");
    fail_write=false;old_actor.position={5,0,0};campaign_player=&new_actor;
    Check(!b.ResolveBeingMethods(&env_holder,&new_actor,nullptr),"pending leg restore allowed actor replacement");
    wrong_readback=true;
    Check(!RestoreRoomScaleBodyOffset(2,"leg_readback")&&pelvis.active&&g_lower_body_pose.active,
        "incorrect whole-chain readback retired a transaction");
    wrong_readback=false;
    leg_write_order.clear();
    Check(RestoreRoomScaleBodyOffset(3,"leg_retry")&&!pelvis.active&&!g_lower_body_pose.active&&b.body_restore_owner_count_==0,
        "verified leg and pelvis restoration failed");
    Check(leg_write_order==std::vector<int>{1,2,3,4,5,6,7,8},"leg restore did not write parent before child");
    for(int i=1;i<=8;++i)Check(old_actor.frames[i].position.x==i+5&&old_actor.frames[i].position.z==0&&new_actor.frames[i].position.x==0,
        "leg restore lost the original actor or applied actor translation twice");
    // A failed setter can have partially mutated the native chain. The entire
    // captured preimage must be restored, even if the failure is in mid-chain.
    campaign_player=&old_actor;pelvis={};pelvis.active=true;pelvis.being_generation=7;pelvis.pelvis_element=0;
    pelvis.natural_up={0,1,0};pelvis.natural_forward={0,0,1};pelvis.actor_at_capture=old_actor.position;
    Check(b.RetainBodyRestoreOwner(7),"retain pelvis for partial leg apply");
    g_lower_body_pose={};fail_write_at=writes+3;
    Check(!ApplyLowerBodyRenderPose(probe,targets)&&!g_lower_body_pose.active&&b.body_restore_owner_count_==1,
        "partial leg apply did not roll back its complete preimage");
    fail_write_at=-1;
    for(int i=1;i<=8;++i)Check(old_actor.frames[i].position.x==i+5&&old_actor.frames[i].position.z==0,
        "partial leg apply leaked a modified frame");
    Check(RestoreRoomScaleBodyOffset(4,"partial_apply")&&b.body_restore_owner_count_==0,"outer lease leaked");
}
void PhysicalWalkPose(const char* local_profile=nullptr){
    PhysicalWalkWorlds natural{},worlds{};
    PhysicalWalkLocals authored{};
    for(std::size_t i=0;i<natural.size();++i){
        natural[i]={{10.F+static_cast<float>(i),20.F-static_cast<float>(i),30.F},
            {0,1,0},{1,0,0},true};
    }
    natural[2].up={0,0,-1};
    authored[0]={{2,3,4},{0,0,.70710678F,.70710678F}};
    authored[1].translation={0,2,0};
    const auto close=[](cojvr::runtime::Vec3 a,cojvr::runtime::Vec3 b){
        return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<.001F;
    };
    Check(BuildPhysicalWalkWorlds(natural,authored,0,worlds),"zero-weight pose rejected");
    for(std::size_t i=0;i<natural.size();++i)Check(close(worlds[i].position,natural[i].position)&&
        close(worlds[i].up,natural[i].up)&&close(worlds[i].forward,natural[i].forward),"natural pose round trip changed frame");
    Check(BuildPhysicalWalkWorlds(natural,authored,1,worlds)&&close(worlds[0].position,natural[0].position)&&
        close(worlds[1].position,{14,23,28})&&close(worlds[1].up,{0,0,-1})&&
        close(worlds[1].forward,{1,0,0})&&close(worlds[2].position,{14,23,26})&&
        close(worlds[5].position,natural[0].position),"authored local matrix or independent leg hierarchy incorrect");
    const auto path=std::filesystem::temp_directory_path()/
        ("cojvr-walk-fixture-"+std::to_string(GetCurrentProcessId())+".bin");
    {
        std::ofstream out(path,std::ios::binary);
        out.write(PhysicalWalkTable::header.data(),PhysicalWalkTable::header.size());
        for(int model=0;model<2;++model)for(int track=0;track<4;++track)
            for(int sample=0;sample<64;++sample)for(int leg=0;leg<8;++leg){
                const std::array<float,7> v{static_cast<float>(sample),static_cast<float>(track),
                    static_cast<float>(model),0,0,0,sample%2?-1.F:1.F};
                out.write(reinterpret_cast<const char*>(v.data()),sizeof(v));
            }
    }
    PhysicalWalkTable table;
    Check(table.Load(path),"valid pose table rejected");
    PhysicalWalkLocals pose{};
    Check(table.Sample(1,3,63.5/64.,pose)&&close(pose[0].translation,{31.5F,3,1})&&
        std::fabs(pose[0].rotation.w)>.999F,"wrapped interpolation or quaternion sign incorrect");
    Check(!table.Sample(2,0,0,pose)&&!table.Sample(0,4,0,pose)&&!table.Sample(0,0,1,pose),"invalid sample accepted");
    PhysicalWalkPlayback playback{};
    PhysicalWalkPhaseSample phase{};phase.direction=PhysicalWalkDirection::forward;
    Check(!playback.Update(table,0,phase,100000,true),"initial sample jumped to full gait");
    Check(playback.Update(table,0,phase,140000,true)&&std::fabs(playback.weight-.25F)<.001F,"gait fade-in incorrect");
    phase.direction=PhysicalWalkDirection::left;
    Check(playback.Update(table,0,phase,180000,true)&&playback.displayed[0].translation.y==0,"direction cut skipped transition");
    phase.direction=PhysicalWalkDirection::none;
    Check(playback.Update(table,0,phase,220000,true)&&std::fabs(playback.weight-.25F)<.001F,"stop fade incorrect");
    Check(!playback.Update(table,0,phase,260000,true),"stop failed to retire gait");
    {std::ofstream out(path,std::ios::binary|std::ios::app);out.put('x');}
    Check(!table.Load(path)&&!table.Sample(0,0,0,pose),"invalid table remained sampleable");
    std::filesystem::remove(path);
    if(local_profile){
        Check(table.Load(local_profile),"original local archive table rejected");
        for(std::size_t model=0;model<2;++model)for(std::size_t track=0;track<4;++track)
            for(int sample=0;sample<64;++sample){
                Check(table.Sample(model,track,sample/64.,pose)&&BuildPhysicalWalkWorlds(natural,pose,1,worlds),
                    "original gait sample failed to compose");
                for(const auto& frame:worlds)Check(ValidLowerBodyFrame(frame),"original gait frame invalid");
            }
    }
}
void PhysicalWalkPhase(){
    PhysicalWalkPoseClock clock{};
    PhysicalWalkPhaseSample walking{};
    walking.fresh=true;
    walking.direction=PhysicalWalkDirection::forward;
    walking.distance_cm=.3;
    walking.phase=.3/234.475;
    auto gait=clock.Update(walking,100000,true);
    Check(gait.direction==PhysicalWalkDirection::forward&&gait.phase==0,"gait clock did not start at rest");
    for(unsigned i=1;i<=38;++i) {
        walking.direction=i%6==0?PhysicalWalkDirection::none:PhysicalWalkDirection::forward;
        gait=clock.Update(walking,100000+10000*i,true);
    }
    Check(gait.phase>.5&&gait.direction==PhysicalWalkDirection::forward,
        "short quiet samples or tiny measured steps prevented reaching the other leg");
    const auto held=gait.phase;
    walking.fresh=false;
    Check(clock.Update(walking,485000,true).phase==held,"duplicate tracking sample advanced animation");
    walking.fresh=true;
    walking.direction=PhysicalWalkDirection::none;
    Check(clock.Update(walking,660000,true).direction==PhysicalWalkDirection::none,
        "a long pause kept the gait active");
    walking.direction=PhysicalWalkDirection::forward;
    Check(clock.Update(walking,680000,false).direction==PhysicalWalkDirection::none,
        "native movement could not cancel the gait");
    PhysicalWalkPhaseTracker tracker{};
    const CameraProbeBasis basis{{0,0,1},{0,1,0},{1,0,0}};
    cojvr::runtime::Pose head{{0,0,0},{},true,true};
    const auto sample=[&](std::uint64_t frame,std::uint64_t pose,std::uint64_t time,
        std::uint64_t recenter=1,bool eligible=true,const CameraProbeBasis* reference=nullptr){
        return tracker.Update(head,reference?*reference:basis,basis,frame,pose,time,7,1,recenter,eligible);
    };
    Check(!sample(1,1,100000).fresh,"first head pose invented a step");
    head.position.z=-.025F;
    auto p=sample(2,2,125000);
    Check(p.direction==PhysicalWalkDirection::forward&&std::fabs(p.distance_cm-2.5)<.001&&
        std::fabs(p.phase-2.5/234.475)<.00001,"forward distance did not drive authored walk phase");
    Check(!sample(3,2,130000).fresh,"duplicate HMD sequence advanced distance");
    head.position.z=-.05F;p=sample(4,3,150000);
    Check(p.direction==PhysicalWalkDirection::forward&&std::fabs(p.distance_cm-5)<.001,
        "fresh HMD sample did not accumulate distance across duplicate renders");
    head.position.x=.025F;p=sample(5,4,175000);
    Check(p.direction==PhysicalWalkDirection::right&&p.direction_changed&&std::fabs(p.phase-2.5/451.025)<.00001,
        "lateral direction did not select its own authored cycle");
    p=sample(6,5,200000);Check(p.direction==PhysicalWalkDirection::none&&p.fresh,"stationary head advanced phase");
    head.position.x=-.5F;p=sample(7,6,225000);
    Check(p.discontinuity&&p.direction==PhysicalWalkDirection::none,"tracking jump produced a walk step");
    head.position.x=0;Check(!sample(8,7,250000,2).fresh,"recenter was treated as physical travel");
    head.position.z-=.025F;Check(!sample(9,8,275000,2,false).fresh,"native movement/blocked context advanced phase");
    Check(!sample(10,9,300000,2).fresh,"resumed gameplay inherited previous movement");
    const CameraProbeBasis rotated{{-1,0,0},{0,1,0},{0,0,1}};
    head.position.z-=.025F;p=sample(11,10,325000,2,true,&rotated);
    Check(p.direction==PhysicalWalkDirection::right,"tracking translation was not projected onto body heading");
    head.position.z-=.025F;Check(!sample(13,11,350000,2).fresh,"missed stereo frame reused old physical displacement");
    head.position.z-=.025F;Check(!sample(14,12,550001,2).fresh,"stale tracking interval produced a step");
}
void Pelvis(){
    auto& b=g_java_player_bridge;auto& tx=g_room_scale_body_offset;
    tx={};tx.active=true;tx.being_generation=7;tx.pelvis_element=12;tx.natural_position={100,200,300};tx.natural_up={0,1,0};tx.natural_forward={0,0,1};
    Check(b.RetainBodyRestoreOwner(7),"retain pelvis owner");old_actor.frames[12].position={101,200,300};
    fail_write=true;Check(!RestoreRoomScaleBodyOffset(1,"failure")&&tx.active,"failed pelvis restore must remain active");fail_write=false;
    const bool replaced=b.ResolveBeingMethods(&env_holder,&new_actor,nullptr);
    Check(!replaced&&b.being_==&old_actor&&old_actor.refs==1,"pending pelvis restore must quarantine bridge replacement");
    if(replaced)return;
    b.ClearBeing(&env_holder);b.Reset();
    Check(b.being_==&old_actor&&old_actor.refs==1&&b.body_restore_owner_count_==1,
        "ClearBeing/Reset dropped pending actor or lease");
    Check(!b.ReleaseBodyRestoreOwner(8)&&!b.RetainBodyRestoreOwner(8),"foreign generation changed lease ownership");
    tx.being_generation=8;const int before=writes;
    Check(!RestoreRoomScaleBodyOffset(2,"wrong_generation")&&writes==before&&tx.active,
        "wrong-generation pelvis restore wrote native state");tx.being_generation=7;
    wrong_readback=true;
    Check(!RestoreRoomScaleBodyOffset(2,"bad_readback")&&tx.active&&b.body_restore_owner_count_==1,
        "successful pelvis setter with bad readback retired the lease");wrong_readback=false;
    fail_read=true;
    Check(!RestoreRoomScaleBodyOffset(2,"read_fault")&&tx.active&&b.body_restore_owner_count_==1,
        "pelvis JNI read failure retired the lease");fail_read=false;
    fail_position=true;const int before_position_fault=writes;
    Check(!RestoreRoomScaleBodyOffset(2,"actor_unavailable")&&tx.active&&writes==before_position_fault&&!pending,
        "pelvis restore wrote without the retained actor position");fail_position=false;
    old_actor.position={5,0,0};
    Check(b.RetainBodyRestoreOwner(7),"retain sibling body transaction");
    Check(RestoreRoomScaleBodyOffset(2,"retry")&&!tx.active,"pelvis restore must retry original owner");
    Check(old_actor.frames[12].position.x==105&&new_actor.frames[12].position.x==0,"restore touched replacement or lost original preimage/rebase");
    Check(b.body_restore_owner_count_==1&&!b.ResolveBeingMethods(&env_holder,&new_actor,nullptr),
        "restoring pelvis released the sibling transaction's actor");
    Check(b.ReleaseBodyRestoreOwner(7)&&b.body_restore_owner_count_==0&&!b.ReleaseBodyRestoreOwner(7),
        "pelvis lease leaked or underflowed");
    Check(b.ResolveBeingMethods(&env_holder,&new_actor,nullptr)&&b.being_==&new_actor,"verified restore must allow replacement");
}
void PelvisApply(){
    auto& b=g_java_player_bridge;auto& tx=g_room_scale_body_offset;
    tx={};tx.being_generation=7;tx.pelvis_element=12;tx.model_observed=true;
    old_actor.frames[12].position={100,200,300};
    CameraRenderStateSnapshot natural{};
    const std::array<float,16> matrix{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    std::memcpy(natural.source_world.data(),matrix.data(),sizeof(matrix));
    cojvr::runtime::Pose head{{0,1.7F,0},{},true,true};
    auto invalid=head;invalid.position_valid=false;
    Check(!ApplyRoomScaleBodyOffset(natural,invalid,1,nullptr)&&b.body_restore_owner_count_==0,
        "skipped pelvis apply acquired an owner lease");
    Check(ApplyRoomScaleBodyOffset(natural,head,1,nullptr)&&tx.active&&b.body_restore_owner_count_==1,
        "actual zero-horizontal-offset pelvis apply did not capture its transaction");
    Check(RestoreRoomScaleBodyOffset(1,"zero_offset")&&!tx.active&&b.body_restore_owner_count_==0,
        "zero-horizontal-offset transaction leaked a lease");
    head.position.x=.1F;fail_write=true;
    Check(!ApplyRoomScaleBodyOffset(natural,head,1,nullptr)&&tx.active&&b.body_restore_owner_count_==1,
        "failed first pelvis mutation lost the captured owner/preimage");
    g_original_render_view=reinterpret_cast<RenderViewFn>(&Natural);
    HookRenderViewImpl(nullptr,nullptr,nullptr);
    Check(tx.active&&b.body_restore_owner_count_==1&&natural_renders==0,
        "render hook forwarded native work with a pending pelvis restore");
    fail_write=false;
    g_long_gun_quarantined=true;
    HookRenderViewImpl(nullptr,nullptr,nullptr);
    Check(!tx.active&&b.body_restore_owner_count_==0&&natural_renders==1&&
        old_actor.frames[12].position.x==100,"failed pelvis apply did not recover its original preimage");
    Check(!g_long_gun_quarantined,"verified cleanup permanently blocked ordinary fire");
    cojvr::runtime::GameplayInputState input{};input.active=true;input.input_context_generation=1;
    input.digital_available=~0U;input.fire_right=true;
    Check(!g_gameplay_controls.Update(input).fire_right,"held fire escaped cleanup release barrier");
    input.fire_right=false;(void)g_gameplay_controls.Update(input);
    input.fire_right=true;
    Check(g_gameplay_controls.Update(input).fire_right,"fresh ordinary fire failed after verified cleanup/release");
    g_original_render_view=nullptr;natural_renders=0;
}
void Arm(){
    auto& b=g_java_player_bridge;auto& tx=g_left_arm_rotation;tx={};tx.active=true;tx.being_generation=7;tx.elements={1,2,3,4};
    Check(b.RetainBodyRestoreOwner(7),"retain arm owner");
    g_arm_element_cache.left_upper_arm=1;g_arm_element_cache.left_forearm=2;g_arm_element_cache.left_foretwist=3;g_arm_element_cache.left_hand=4;
    tx.natural_geometry.upper_element_position={10,0,0};tx.natural_geometry.forearm_element_position={20,0,0};
    tx.natural_geometry.foretwist_element_position={30,0,0};tx.natural_geometry.hand_element_position={40,0,0};
    tx.natural_geometry.upper_element_up=tx.natural_geometry.forearm_element_up=tx.natural_geometry.foretwist_element_up=tx.natural_geometry.hand_element_up={0,1,0};
    tx.natural_geometry.upper_element_forward=tx.natural_geometry.forearm_element_forward=tx.natural_geometry.foretwist_element_forward=tx.natural_geometry.hand_element_forward={0,0,1};
    tx.natural_geometry.shoulder={10,0,0};tx.natural_geometry.elbow={20,0,0};tx.natural_geometry.wrist={40,0,0};
    fail_write=true;
    Check(!RestoreAppliedArmRotation(true,tx,1,"failure"),"injected arm restore should fail");
    Check(tx.active,"failed diagnostic arm restore must remain active");
    fail_write=false;
    const int before=writes;fail_position=true;
    Check(!RestoreAppliedArmRotation(true,tx,1,"actor_unavailable")&&tx.active&&writes==before,
        "unavailable actor position allowed arm writes or retired transaction");fail_position=false;
    tx.being_generation=8;
    Check(!RestoreAppliedArmRotation(true,tx,1,"wrong_generation")&&tx.active&&writes==before,
        "wrong-generation arm restore wrote native state");tx.being_generation=7;
    fail_write_at=writes+2;
    Check(!RestoreAppliedArmRotation(true,tx,1,"partial_write")&&tx.active&&b.body_restore_owner_count_==1,
        "partial arm restore lost owner or preimage");fail_write_at=-1;
    fail_read=true;
    Check(!RestoreAppliedArmRotation(true,tx,1,"read_fault")&&tx.active&&b.body_restore_owner_count_==1,
        "arm read fault retired pending restore");fail_read=false;
    fail_read=true;g_original_render_view=reinterpret_cast<RenderViewFn>(&Natural);
    HookRenderViewImpl(nullptr,nullptr,nullptr);
    Check(tx.active&&natural_renders==0,"render hook forwarded native work with a pending arm restore");
    fail_read=false;g_original_render_view=nullptr;
    wrong_readback=true;
    Check(!RestoreAppliedArmRotation(true,tx,1,"bad_readback")&&tx.active&&b.body_restore_owner_count_==1,
        "arm readback disagreement retired pending restore");wrong_readback=false;
    b.ClearBeing(&env_holder);b.Reset();
    Check(b.being_==&old_actor&&old_actor.refs==1&&b.body_restore_owner_count_==1,
        "arm lease did not quarantine ClearBeing/Reset");
    Check(!b.ResolveBeingMethods(&env_holder,&new_actor,nullptr),"unverified arm restore allowed replacement");
    fail_write=true;
    ShutdownCameraProbe();
    Check(tx.active&&b.being_==&old_actor&&b.body_restore_owner_count_==1,
        "shutdown discarded pending arm preimage/owner");
    fail_write=false;
    old_actor.position={5,0,0};
    Check(RestoreAppliedArmRotation(true,tx,1,"retry")&&!tx.active&&b.body_restore_owner_count_==0,
        "arm restoration could not retry and verify");
    Check(old_actor.frames[1].position.x==15&&old_actor.frames[4].position.x==45&&
        new_actor.frames[1].position.x==0,"arm retry lost actor rebase or touched replacement");
    Check(b.ResolveBeingMethods(&env_holder,&new_actor,nullptr),"verified arm restore still blocked replacement");
}
}
int main(int argc,char** argv){Bind();if(argc>1&&std::string(argv[1])=="lower_body")CheckLowerBodyRenderProbe();else if(argc>1&&std::string(argv[1])=="lower_body_restore")LowerBodyRestore();else if(argc>1&&std::string(argv[1])=="physical_walk")PhysicalWalkPhase();else if(argc>1&&std::string(argv[1])=="physical_walk_pose")PhysicalWalkPose(argc>2?argv[2]:nullptr);else if(argc>1&&std::string(argv[1])=="trace")MountedTraceEntry();else if(argc>1&&std::string(argv[1])=="reference")MountedPlayerReference();else if(argc>1&&std::string(argv[1])=="yaw")MountedYaw();else if(argc>1&&std::string(argv[1])=="arm")Arm();else {PelvisApply();Pelvis();}
std::cout<<(failures?"FAILED":"PASS")<<" body restoration production/JNI fixture\n";return failures?1:0;}
