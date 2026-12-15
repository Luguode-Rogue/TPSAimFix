#include "Config.h"
#include "Engine.h"
#include "Log.h"
#include "ShotTrace.h"

#include "Runtime.h"

namespace
{
    using FillLaunch = bool (*)(Engine::LaunchDataView*);
    using SetAngles = void (*)(const Vec3*, float*, float*);
    FillLaunch originalFill{};
    SetAngles directionToAngles{};
    Config config{};
    std::atomic<unsigned> samples{};
    // A miss is a valid open line. A failed physics query must never authorize
    // moving the origin to the other side of cover.
    enum class Trace { clear, hit, error };

    using ShotTrace::Segment;

    Trace CastSegment(void* world, Segment segment, Vec3 start, Vec3 end, Vec3& point, unsigned& layer)
    {
        if (Length(end - start) < 0.001F) {
            point = end;
            return Trace::clear;
        }
        bool hit{};
        if (!ShotTrace::Cast(world, segment, start, end, point, layer, hit) || !Finite(point)) {
            return Trace::error;
        }
        return hit ? Trace::hit : Trace::clear;
    }

}

const char* ResolveShot(const Engine::LaunchDataView& data, Shot& shot, float distance)
    {
        Vec3 eye{}, forward{};
        if (!Engine::ReadSightLine(eye, forward)) {
            return "worldCameraUnavailable";
        }
        void* world = Engine::PlayerWorld(data.shooter);
        if (!world) {
            return "physicsWorldUnavailable";
        }

        const Vec3 muzzle = data.origin;
        const Vec3 player = Engine::PlayerPosition(data.shooter);
        const Vec3 shoulder{ player.x, player.y, muzzle.z };
        const float depth = Dot(shoulder - eye, forward);
        const Vec3 sightOrigin = eye + forward * depth;
        const float range = Engine::ProjectileRange(data.projectileBase);
        if (!Finite(muzzle) || !Finite(shoulder) || !Finite(sightOrigin) || !std::isfinite(range)) {
            return "invalidLaunchGeometry";
        }
        // The engine allows range=0 for lifetime-limited projectiles. This
        // distance only bounds the aim query, never the projectile's lifetime.
        const float reach = (std::max)(range, distance * unitsPerMeter + Length(muzzle - shoulder));
        Vec3 focus{};
        bool attempted{};
        Engine::Cast(world, eye, sightOrigin + forward * reach, focus, attempted);
        if (!attempted || !Finite(focus)) {
            return "cameraTraceFailed";
        }
        shot.cameraFocus = focus;
        shot.meters = Length(focus - shoulder) / unitsPerMeter;
        shot.origin = muzzle;
        shot.target = focus;
        shot.path = "muzzle";

        Vec3 contact{};
        const auto barrel = CastSegment(world, Segment::barrel, shoulder, muzzle, contact, shot.layer);
        if (barrel == Trace::error) {
            return "barrelTraceFailed";
        }
        if (barrel == Trace::hit) {
            // Keep the shot on the player's side when the model clips a wall.
            shot.origin = shoulder;
            shot.target = contact;
            shot.path = "barrelBlocked";
            return nullptr;
        }
        if (Dot(focus - shoulder, forward) <= 0.0F) {
            // A wall between the camera and the player is behind the shot.
            // Do not reverse a projectile or move it past the obstruction.
            shot.target = muzzle + forward;
            shot.path = "cameraBlocked";
            return nullptr;
        }
        if (Dot(focus - muzzle, forward) <= 0.0F) {
            shot.origin = shoulder;
            shot.path = "insideBarrelLength";
            return nullptr;
        }
        if (shot.meters <= distance * 0.6F) {
            return nullptr;
        }
        const float t = (std::min)((shot.meters - distance * 0.6F) / (distance * 0.4F), 1.0F);
        const float weight = t * t * (3.0F - 2.0F * t);
        const Vec3 candidate = muzzle + (sightOrigin - muzzle) * weight;
        const auto shift = CastSegment(world, Segment::relocation, muzzle, candidate, contact, shot.layer);
        if (shift == Trace::error) {
            return "originSweepFailed";
        }
        if (shift == Trace::hit) {
            shot.path = "shiftBlocked";
            return nullptr;
        }
        // Only immediate cover can veto relocation. Beyond the guard, the
        // muzzle-to-focus diagonal is not the path of a camera-line shot.
        constexpr float guard = 5.0F * unitsPerMeter;
        const Vec3 delta = focus - muzzle;
        const float span = Length(delta);
        const float nearDistance = (std::min)(span, guard);
        const Vec3 nearEnd = span <= guard ? focus : muzzle + delta * (guard / span);
        const auto line = CastSegment(world, Segment::forward, muzzle, nearEnd, contact, shot.layer);
        if (line == Trace::error) {
            return "muzzleTraceFailed";
        }
        if (line == Trace::hit && Length(contact - focus) > 0.5F) {
            shot.blockerMeters = Length(contact - muzzle) / unitsPerMeter;
            shot.path = "muzzleBlocked";
            return nullptr;
        }
        // A companion can stand on the original firing line while the
        // converging muzzle-to-focus segment already passes beside them.
        const Vec3 original = Engine::DirectionFromAngles(data.zAngle, data.xAngle);
        const auto front = CastSegment(world, Segment::forward, muzzle, muzzle + original * nearDistance, contact, shot.layer);
        if (front == Trace::error) {
            return "frontTraceFailed";
        }
        if (front == Trace::hit && (shot.layer == 8 || shot.layer == 30 || shot.layer == 33)) {
            shot.blockerMeters = Length(contact - muzzle) / unitsPerMeter;
            shot.path = "frontBlocked";
            shot.target = muzzle + original * nearDistance;
            return nullptr;
        }
        shot.blend = weight;
        shot.origin = candidate;
        shot.path = weight < 1.0F ? "transition" : "sight";
        return nullptr;
    }

namespace
{
    bool FillPlayerShot(Engine::LaunchDataView* data)
    {
        if (!originalFill(data)) {
            return false;
        }
        const auto settings = options.load();
        if (!settings.apply && !settings.display) return true;
        if (!data->shooter || data->shooter != Engine::Player() || !data->weapon[0]) {
            return true;
        }
        const int state = Engine::CameraStateIndex();
        if (state < 0) {
            Log("TPSAimFix error: camera state unavailable during player fire.");
            return !settings.apply;
        }
        if (state != Offsets::CameraState_ThirdPerson2) {
            return true;
        }
        if (settings.display && settings.impacts) BeginGroup(data);
        if (!settings.apply) return true;
        Shot shot{};
        if (const char* error = ResolveShot(*data, shot, settings.distance())) {
            Log("TPSAimFix error: %s weapon=%08X", error, Engine::FormId(data->weapon[0]));
            return false;
        }
        const Vec3 delta = shot.target - shot.origin;
        if (!Finite(delta) || Length(delta) < 0.001F) {
            Log("TPSAimFix error: degenerate direction path=%s", shot.path);
            return false;
        }
        float yaw{}, pitch{};
        directionToAngles(&delta, &yaw, &pitch);
        if (!std::isfinite(yaw) || !std::isfinite(pitch)) {
            Log("TPSAimFix error: engine returned invalid angles path=%s", shot.path);
            return false;
        }
        if (config.diagnostic && samples.fetch_add(1) < static_cast<unsigned>(config.maxLogShots)) {
            Log("TPSAimFix path=%s distance=%.3fm blend=%.3f muzzle=(%.2f,%.2f,%.2f) "
                "origin=(%.2f,%.2f,%.2f) focus=(%.2f,%.2f,%.2f) yaw=%.5f pitch=%.5f layer=%u blockerMeters=%.3f",
                shot.path, shot.meters, shot.blend, data->origin.x, data->origin.y, data->origin.z,
                shot.origin.x, shot.origin.y, shot.origin.z, shot.target.x, shot.target.y,
                shot.target.z, yaw, pitch, shot.layer, shot.blockerMeters);
        }
        data->origin = shot.origin;
        data->zAngle = yaw;
        data->xAngle = pitch;
        return true;
    }

    bool Install(const F4SEInterface* f4se)
    {
        const auto base = Engine::Base();
        auto* site = reinterpret_cast<std::uint8_t*>(base + Offsets::PlayerFillCall);
        // Only the weapon fire caller. Keep the original Fill, spread loop and
        // Projectile::Launch entry intact, including their unwind information.
        constexpr std::uint8_t expected[]{ 0xE8, 0x45, 0xD7, 0xC7, 0x00, 0x84, 0xC0, 0x75, 0x21 };
        if (std::memcmp(site, expected, sizeof(expected)) != 0) {
            Log("TPSAimFix error: player fill call differs at +34D656, possible plugin conflict.");
            return false;
        }
        auto* launch = reinterpret_cast<std::uint8_t*>(base + Offsets::PlayerWeaponFireReturn - 5);
        constexpr std::uint8_t launchBytes[]{0xE8,0xDD,0xC8,0xC7,0};
        if (std::memcmp(launch,launchBytes,5)!=0) {
            Log("TPSAimFix error: launch caller conflict at +34D97E");
            return false;
        }
        const auto span = static_cast<SIZE_T>(launch+5-site);
        auto* pool = static_cast<F4SETrampolineInterface*>(f4se->QueryInterface(kInterface_Trampoline));
        if (!pool || pool->interfaceVersion < F4SETrampolineInterface::kInterfaceVersion) {
            Log("TPSAimFix error: F4SE trampoline interface unavailable.");
            return false;
        }
        std::uint8_t jump[]{ 0xFF, 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        auto* relay = pool->AllocateFromBranchPool(f4se->GetPluginHandle(), 2*sizeof(jump));
        const auto displacement = reinterpret_cast<std::intptr_t>(relay) -
            reinterpret_cast<std::intptr_t>(site + 5);
        const auto second = reinterpret_cast<std::intptr_t>(relay) + sizeof(jump) - reinterpret_cast<std::intptr_t>(launch+5);
        if (!relay || static_cast<std::intptr_t>(second)<INT32_MIN || static_cast<std::intptr_t>(second)>INT32_MAX || displacement < INT32_MIN || displacement > INT32_MAX) {
            Log("TPSAimFix error: no reachable F4SE branch pool allocation.");
            return false;
        }
        originalFill = reinterpret_cast<FillLaunch>(base + Offsets::LaunchDataFill);
        directionToAngles = reinterpret_cast<SetAngles>(base + Offsets::DirectionToAngles);
        const auto hook = &FillPlayerShot;
        std::memcpy(jump + 6, &hook, sizeof(hook));
        std::memcpy(relay, jump, sizeof(jump));
        const auto capture = &CaptureLaunch;
        std::memcpy(jump+6,&capture,sizeof(capture));
        std::memcpy(static_cast<std::uint8_t*>(relay)+sizeof(jump),jump,sizeof(jump));
        if (!FlushInstructionCache(GetCurrentProcess(), relay, 2*sizeof(jump))) {
            Log("TPSAimFix error: relay cache flush failed (%lu).", GetLastError());
            return false;
        }
        DWORD protection{};
        if (!VirtualProtect(site, span, PAGE_EXECUTE_READWRITE, &protection)) {
            Log("TPSAimFix error: call site protection failed (%lu).", GetLastError());
            return false;
        }
        const auto offset = static_cast<std::int32_t>(displacement);
        std::memcpy(site + 1, &offset, sizeof(offset));
        const auto offset2 = static_cast<std::int32_t>(second);
        std::memcpy(launch+1,&offset2,sizeof(offset2));
        DWORD previous{};
        if (!VirtualProtect(site, span, protection, &previous)) {
            Log("TPSAimFix error: restoring call site protection failed (%lu).", GetLastError());
        }
        if (!FlushInstructionCache(GetCurrentProcess(), site, span)) {
            Log("TPSAimFix error: call site cache flush failed (%lu).", GetLastError());
        }
        // The live call references this DLL. F4SE must keep it loaded.
        return true;
    }
}

extern "C" __declspec(dllexport) bool F4SEPlugin_Query(const F4SEInterface* f4se, PluginInfo* info)
{
    info->infoVersion = PluginInfo::kInfoVersion;
    info->name = "TPSAimFix";
    info->version = 13;
    return f4se && !f4se->isEditor && f4se->runtimeVersion == RUNTIME_VERSION_1_10_163;
}

extern "C" __declspec(dllexport) bool F4SEPlugin_Load(const F4SEInterface* f4se)
{
    if (!f4se || f4se->isEditor || f4se->runtimeVersion != RUNTIME_VERSION_1_10_163) {
        return false;
    }
    config = LoadConfig();
    ReloadSettings();
    if (!Install(f4se)) {
        return false;
    }
    WatchSettings();
    if (!RegisterHud(f4se)) Log("ERROR: HUD registration failed; trajectory display unavailable.");
    Log("TPSAimFix 0.7.2 installed, MCM + Scaleform dual reticle.");
    return true;
}
