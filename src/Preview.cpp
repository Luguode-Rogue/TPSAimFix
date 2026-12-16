#include "Runtime.h"
#include "Log.h"
#include "ShotTrace.h"
#include <cstring>
#include <mutex>
#include <vector>

namespace {
template<class T=void*> T read(const void* p, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(p)+offset);
}
struct Group {
    Engine::LaunchDataView* data;
    unsigned id, generation;
};
thread_local Group current{};
std::atomic<unsigned> serial{};
struct Record {
    unsigned id, handle, generation, weapon;
    ULONGLONG start;
    Vec3 point{};
    bool hit{};
};
std::mutex recordsLock;
std::vector<Record> records;
// Native 1.10.163 equip-index lookup takes the process lock and retains
// both instance pointers. Match the releases in the fire-node getter.
struct Equipped {
    void* weapon{};
    void* instance{};
    void* slot{};
    unsigned index{UINT32_MAX}, pad{};
    void* data{};
    ~Equipped() {
        if (data && InterlockedDecrement(reinterpret_cast<long*>(static_cast<char*>(data)+8))==0)
            reinterpret_cast<void(*)(void*)>(read(read(data,0),8))(data);
        if (instance && InterlockedDecrement(reinterpret_cast<long*>(static_cast<char*>(instance)+8))==0)
            reinterpret_cast<void(*)(void*,int)>(read(read(instance,0),0))(instance,1);
    }
};
static_assert(sizeof(Equipped)==0x28);
std::atomic<unsigned> reported{};

// Hold the reference only for the duration of this lookup.
bool impact(Record& r) {
    using Lookup=bool(*)(const unsigned*,void**);
    auto lookup=reinterpret_cast<Lookup>(Engine::Base()+Offsets::LookupREFRByHandle);
    void* ref{};
    unsigned zero{}, count{};
    bool processed{};
    void* array{};
    if (lookup(&r.handle,&ref) && ref)
        r.hit=Engine::ReadFirstImpact(ref,array,count,r.point,processed);
    if (ref) lookup(&zero,&ref);
    if (r.hit) {
        r.start=GetTickCount64();
        if (reported.fetch_add(1)<32)
            Log("impact group=%u handle=%08X xyz=%.1f %.1f %.1f",r.id,r.handle,r.point.x,r.point.y,r.point.z);
    }
    return r.hit;
}
void collect(Frame& f,unsigned weapon) {
    std::vector<Record> pending;
    { std::lock_guard lock(recordsLock); pending.swap(records); }
    for (auto& r:pending) {
        if (r.generation!=f.generation || r.weapon!=weapon) continue;
        if (f.time-r.start >= (r.hit?1000ULL:5000ULL) && f.time>=r.start) {
            if (!r.hit && reported.fetch_add(1)<32) Log("impact unavailable group=%u handle=%08X",r.id,r.handle);
            continue;
        }
        if ((r.hit || impact(r)) && f.count<96) f.hits[f.count++]=r.point;
        std::lock_guard lock(recordsLock);
        if (records.size()<192) records.push_back(r);
    }
}

bool predict(Path& path, Frame& f, void* world, void* projectile, Vec3 pos, Vec3 dir) {
    const auto flags=read<unsigned>(projectile,0xC0);
    const float speed=read<float>(projectile,0xC8), gravity=read<float>(projectile,0xC4);
    const float life=read<float>(projectile,0x128);
    float distance=Engine::ProjectileRange(projectile);
    f.beam=(flags&0x7F0000)==0x40000;
    // MotionBeam and Hitscan are independent flags. Both can trace a
    // straight path to first contact without a projectile flight speed.
    const bool ray=f.beam || (flags&1)!=0;
    const bool ballistic=!ray && (flags&0x7F0000)==0x10000 && !(flags&0x2000) &&
        std::isfinite(speed) && speed>0 && std::isfinite(gravity) && std::isfinite(life);
    if (ballistic && life>0)
        distance=distance>0 ? std::min(distance,speed*life) : speed*life;
    f.initialOnly=(!ballistic && !ray) || !(distance>0);
    if (f.initialOnly) distance=5*unitsPerMeter;
    f.curve=ballistic && !f.initialOnly && gravity!=0;
    const float duration=f.curve? distance/speed:0;
    f.capped=duration>1.2f;
    const int segments=f.curve ? static_cast<int>(std::clamp(std::ceil(duration*20),2.f,24.f)):1;
    path.points[path.count++]=pos;
    for (int i=1;i<=segments;++i) {
        const float u=static_cast<float>(i)/segments;
        Vec3 to=pos+dir*(distance*u);
        if(f.curve) to.z-=0.5f*9.81f*unitsPerMeter*gravity*duration*duration*u*u;
        Vec3 end=to;
        if (!Finite(to) || (!f.initialOnly && !ShotTrace::Cast(world,ShotTrace::Segment::forward,
              path.points[path.count-1],to,end,path.contactLayer,path.contact)) || !Finite(end)) return false;
        path.points[path.count++]=end;
        if(path.contact) break;
    }
    return true;
}
void sample(Frame& f, Options settings) {
    auto player=Engine::Player();
    static unsigned previous=UINT32_MAX;
    const int cameraState=Engine::CameraStateIndex();
    const unsigned bits=player?read<unsigned>(player,0x134):0;
    const unsigned key=(unsigned(cameraState)<<8) | ((bits>>1)&7) | (((bits>>14)&15)<<3);
    static unsigned changes{};
    if(key!=previous && changes<32) {
        Log("HUD sample camera=%d drawn=%u gun=%u aimOnly=%d",cameraState,(bits>>1)&7,(bits>>14)&15,settings.aimOnly);
        previous=key;
        ++changes;
    }
    if (!player || cameraState!=Offsets::CameraState_ThirdPerson2) return;
    const auto state=bits;
    const unsigned gun=(state>>14)&15;
    if (((state>>1)&7)!=3) return;
    const bool aiming=gun==6 || gun==8;
    f.debug=settings.display && (!settings.aimOnly || aiming);
    f.reticle=settings.reticle && (!settings.reticleAimOnly || aiming);
    if (!f.debug && !f.reticle) return;
    auto process=read(player,0x300);
    Equipped item{};
    if(!process || !reinterpret_cast<bool(*)(void*,unsigned,Equipped*)>(Engine::Base()+Offsets::GetEquippedWeapon)(process,0,&item)) return;
    auto weapon=item.weapon;
    if (!weapon || read<unsigned char>(weapon,0x1A)!=0x2B) return;
    f.weaponId=Engine::FormId(weapon);
    auto equipped=item.data;
    auto instance=item.instance;
    if(!instance) instance=static_cast<char*>(weapon)+0x198;
    auto ranged=read(instance,0x98);
    if (!ranged || !equipped) return;
    auto ammo=read(equipped,0x10);
    auto projectile=read(ranged,0);
    if (!projectile && ammo) projectile=read(ammo,0x160);
    if (!projectile || read<unsigned char>(projectile,0x1A)!=0x33) { f.error="弹丸数据不可用"; return; }
    auto node=reinterpret_cast<void*(*)(void*,unsigned)>(Engine::Base()+Offsets::GetFireNode)(player,item.index);
    if (!node) { f.error="发射节点不可用"; return; }
    if (!Engine::GetWorldCamera(f.camera)) { f.error="镜头投影不可用"; return; }
    Engine::LaunchDataView data{};
    data.shooter=player;
    data.projectileBase=projectile;
    data.origin=read<Vec3>(node,0xA0);
    // 1.10.163: mirror the player fire-node branch of Fill without firing.
    if(!reinterpret_cast<bool(*)(void*)>(read(read(player,0),0x470))(player))
        data.origin=data.origin+Engine::ReadVec3(reinterpret_cast<void*>(Engine::Base()+Offsets::OriginOffsetVector));
    Vec3 dir=read<Vec3>(player,0x720)-data.origin;
    auto camera=*reinterpret_cast<void**>(Engine::Base()+Offsets::g_playerCamera);
    const Vec3 axis=Normalize(read<Vec3>(node,0x80));
    if ((read<unsigned>(weapon,0x2A8)&(1<<19)) ||
        reinterpret_cast<bool(*)(void*)>(Engine::Base()+Offsets::QFreeRotationMode)(camera)) dir=axis;
    else {
        if ((read<unsigned>(projectile,0xC0)&0x7F0000)==0x40000) {
            const auto diff=Engine::PlayerPosition(player)-data.origin;
            data.origin=data.origin+axis*(diff.x*axis.x+diff.y*axis.y);
        }
        dir=Dot(dir,f.camera.forward)>0?Normalize(dir):f.camera.forward;
    }
    if(!Finite(dir) || Length(dir)<0.99f) { f.error="原版方向不可用"; return; }
    Engine::AnglesFromDirection(dir,data.zAngle,data.xAngle);
    f.pellets=read<unsigned char>(ranged,0x2C);
    f.error=ResolveShot(data,f.shot,settings.distance());
    if(f.error) return;
    auto world=Engine::PlayerWorld(player);
    Vec3 corrected=Normalize(f.shot.target-f.shot.origin);
    if(!world || Length(corrected)<0.99f) { f.error="修正方向不可用"; return; }
    f.angle=AngleDeg(dir,corrected);
    const bool compare=f.debug && (settings.both || settings.details);
    if (((compare || !settings.apply) && !predict(f.paths[0],f,world,projectile,data.origin,dir)) ||
        ((compare || settings.apply) && !predict(f.paths[1],f,world,projectile,f.shot.origin,corrected))) {
        f.error="预览碰撞查询失败"; return;
    }
    const Path& active=f.paths[settings.apply];
    // Record changes in near cover even when the debug overlay is off.
    static unsigned lastCover=UINT32_MAX;
    const float hitMeters=active.contact ? Length(active.points[active.count-1]-active.points[0])/unitsPerMeter : -1.f;
    const unsigned cover=active.contact && hitMeters<=5.f ? active.contactLayer : UINT32_MAX;
    if(cover!=lastCover) {
        lastCover=cover;
        Log("HUD cover path=%s near=%d contact=%d layer=%u hitMeters=%.3f focusMeters=%.3f",
            f.shot.path,cover!=UINT32_MAX,active.contact,active.contactLayer,hitMeters,f.shot.meters);
    }
    static unsigned previousProjectile{},previousMode{};
    const unsigned projectileId=Engine::FormId(projectile);
    const unsigned mode=(f.initialOnly?1u:0u)|(f.beam?2u:0u)|(f.curve?4u:0u);
    if(projectileId!=previousProjectile || mode!=previousMode) {
        previousProjectile=projectileId;
        previousMode=mode;
        Log("HUD preview weapon=%08X projectile=%08X flags=%08X range=%.1f beam=%d curve=%d initialOnly=%d firstSampleContact=%d",
            f.weaponId,projectileId,read<unsigned>(projectile,0xC0),Engine::ProjectileRange(projectile),
            f.beam,f.curve,f.initialOnly,active.contact);
    }
    if(f.reticle && !f.initialOnly && active.contact) {
        const Vec3 hit=active.points[active.count-1];
        const float gap=Dot(f.shot.cameraFocus-hit,f.camera.forward);
        f.blocked=(settings.apply && !std::strcmp(f.shot.path,"barrelBlocked")) ||
            (Length(hit-data.origin)<=5.f*unitsPerMeter && gap>=0.10f*unitsPerMeter);
    }
    if(!f.debug) return;
    if(f.pellets>1) {
        auto model=read(equipped,0x20);
        if(model && read(model,0x88)==player) {
            // Same interpolation as +84258B..+8425C7, before per-shot multipliers.
            const float cone=reinterpret_cast<float(*)(void*)>(Engine::Base()+Offsets::GetFireConeRadius)(model);
            if(std::isfinite(cone) && cone>=0) f.cone=cone;
        }
    }
    if(settings.impacts) collect(f,Engine::FormId(weapon));
}
}
void BeginGroup(Engine::LaunchDataView* data) { current={data,++serial,epoch.load()}; }
void* CaptureLaunch(unsigned* out, Engine::LaunchDataView* data,void* a,void* b) {
    const auto group=current;
    auto result=reinterpret_cast<decltype(&CaptureLaunch)>(Engine::Base()+Offsets::Projectile_Launch)(out,data,a,b);
    const auto settings=options.load();
    if (settings.display && settings.impacts && group.data==data && Engine::CameraStateIndex()==8 && group.generation==epoch &&
        data->shooter==Engine::Player() && out && *out && *out!=UINT32_MAX) {
        Record r{group.id,*out,group.generation,Engine::FormId(data->weapon[0]),GetTickCount64()};
        impact(r);
        std::lock_guard lock(recordsLock);
        if (records.size()==192) records.erase(records.begin());
        records.push_back(r);
    }
    return result;
}
void ClearHistory() {
    std::lock_guard lock(recordsLock);
    records.clear();
}
Frame Sample(Options settings,unsigned generation) {
    Frame f{};
    f.generation=generation;
    f.time=GetTickCount64();
    sample(f,settings);
    if (!f.shot.path || f.error) ClearHistory();
    return f;
}
