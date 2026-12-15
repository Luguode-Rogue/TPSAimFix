#pragma once
#include "Engine.h"
#include <atomic>

struct Options {
    bool apply{true}, display{}, aimOnly{}, both{true}, impacts{true}, details{};
    unsigned char halfMeters{10};
    unsigned char reticle:1 {};
    unsigned char reticleAimOnly:1 {};
    unsigned char reticleAlways:1 {};
    unsigned char reserved:5 {};
    float distance() const { return halfMeters * 0.5f; }
};
static_assert(sizeof(Options)==8);
inline std::atomic<Options> options;
inline std::atomic<unsigned> epoch{};
inline std::atomic<bool> loading{}, badSettings{};
void ReloadSettings();
void WatchSettings();
bool RegisterHud(const F4SEInterface* api);
void BeginGroup(Engine::LaunchDataView*);
void* CaptureLaunch(unsigned*, Engine::LaunchDataView*, void*, void*);
inline constexpr float unitsPerMeter = 69.99125F;
struct Shot {
    Vec3 origin, target, cameraFocus;
    float meters{}, blend{}, blockerMeters{-1.f};
    const char* path{};
    unsigned layer{};
};
const char* ResolveShot(const Engine::LaunchDataView&, Shot&, float);
struct Path {
    Vec3 points[25]{};
    unsigned count{};
    unsigned contactLayer{};
    bool contact{};
};
struct Frame {
    Engine::CameraInfo camera{};
    Path paths[2]{};
    Vec3 hits[96]{};
    unsigned count{}, pellets{}, generation{};
    ULONGLONG time{};
    Shot shot{};
    float angle{}, cone{-1};
    const char* error{};
    bool initialOnly{}, curve{}, capped{}, beam{};
    bool debug{}, reticle{}, blocked{};
    unsigned weaponId{};
};
Frame Sample(Options settings, unsigned generation);
void ClearHistory();
