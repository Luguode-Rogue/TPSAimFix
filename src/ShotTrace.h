#pragma once

#include "Engine.h"
#include <bit>
#include <intrin.h>

namespace ShotTrace
{
    // RayCastWorld (identified per runtime by Offsets::RayCastWorld). Use the engine's closest-hit
    // collector and a per-query layer mask, never modify global camera filters.
    struct Filter
    {
        std::uintptr_t vtable;
        std::uint32_t referenceState{ 0xFFFF0001 };
        std::uint32_t reserved{};
        std::uint64_t type{ 4 };
        std::uint64_t layers{};
        std::uint32_t excludedGroup{ 0x90000 }; // player group used by RayCastWorld
        bool includeDisabled{};
    };

    struct alignas(16) Query
    {
        Filter* filter;
        std::uint16_t material{ 0xFFFF };
        std::uint16_t padding{};
        std::uint32_t collisionInfo{ UINT32_MAX };
        std::uint64_t userData{};
        std::uint64_t detail{};
        Vec4 origin{};
        Vec4 direction{};
        Vec4 inverse{};
        std::uint32_t flags{};
        std::uint8_t tail[12]{};
    };

    struct alignas(16) Collector
    {
        std::uintptr_t vtable;
        std::uint64_t hints{};
        Vec4 threshold{};
        Vec4 position{};
        Vec4 normal{};
        float fraction{};
        std::uint32_t padding{};
        std::uint8_t queryBody[0x18]{};
        std::uint8_t hitBody[0x18]{};
        std::uint64_t result{};
        bool hit{};
        std::uint8_t tail[15]{};
    };
    static_assert(offsetof(Filter, layers) == 0x18);
    static_assert(sizeof(Query) == 0x60 && offsetof(Query, origin) == 0x20);
    static_assert(sizeof(Collector) == 0x90 && offsetof(Collector, fraction) == 0x40);
    static_assert(offsetof(Collector, hit) == 0x80);

    inline float Inverse(float component)
    {
        return component == 0.0F ? std::bit_cast<float>(0x7F7FFFEEu) : 1.0F / component;
    }

    enum class Segment { barrel, relocation, forward };

    inline bool Cast(void* world, Segment segment, Vec3 start, Vec3 end, Vec3& point, unsigned& layer, bool& hit)
    {
        const auto base = Engine::Base();
        const auto filters = *reinterpret_cast<const std::uintptr_t*>(base + Offsets::ShotTrace_Filters);
        auto* physics = *reinterpret_cast<void**>(reinterpret_cast<std::uintptr_t>(world) + 0x60);
        if (!filters || !physics) {
            return false;
        }
        Filter filter{ base + Offsets::HknpVtbl_CustomCollisionFilter };
        // The relocation segment runs back through the shooter's own pose.
        // Test geometry there, keep character volumes on the barrel segment
        // and include individual limbs on the two outward traces.
        constexpr auto bodies = (1ULL << 8) | (1ULL << 33);
        constexpr auto controller = 1ULL << 30;
        // Fallout4.esm COLL L_PROJECTILE includes solid clutter, props,
        // large debris, large clutter and no-cut clutter. The camera mask
        // alone does not cover these movable/destructible scene objects.
        constexpr auto cover = (1ULL << 4) | (1ULL << 10) | (1ULL << 20) |
            (1ULL << 29) | (1ULL << 55);
        filter.layers = (*reinterpret_cast<const std::uint64_t*>(filters + 0x2D8) | cover)
            & ~(bodies | controller);
        if (segment != Segment::relocation) {
            filter.layers |= controller;
        }
        if (segment == Segment::forward) {
            filter.layers |= bodies;
        }
        const float scale = *reinterpret_cast<const float*>(base + Offsets::ShotTrace_Scale);
        const Vec3 from = start * scale;
        const Vec3 delta = end * scale - from;
        const unsigned signs = (delta.x >= 0.0F ? 1u : 0u) |
            (delta.y >= 0.0F ? 2u : 0u) | (delta.z >= 0.0F ? 4u : 0u);
        Query query{ &filter };
        query.origin = { from.x, from.y, from.z, 0.0F };
        query.direction = { delta.x, delta.y, delta.z, 1.0F };
        query.inverse = { Inverse(delta.x), Inverse(delta.y), Inverse(delta.z),
            std::bit_cast<float>(0x3F000000u | signs) };
        Collector closest{ base + Offsets::HknpVtbl_ClosestHitCollector };
        using Reset = void (*)(Collector*);
        reinterpret_cast<Reset>(reinterpret_cast<void**>(base + Offsets::HknpVtbl_ClosestHitCollector)[Offsets::Vtbl_HknpClosestHitCollector_Reset])(&closest);

        // Match the caller's Havok read-lock and thread context at +822F2F.
        const auto tlsIndex = *reinterpret_cast<const unsigned*>(base + Offsets::ShotTrace_TlsIndex);
        auto* tls = reinterpret_cast<std::uint8_t**>(__readgsqword(0x58))[tlsIndex];
        auto& context = *reinterpret_cast<unsigned*>(tls + 0x9C0);
        const unsigned previous = context;
        const bool needLock = !tls[0x1539];
        using Lock = void (*)(void*);
        using CastRay = void (*)(void*, Query*, Collector*);
        context = 0x33;
        if (needLock) {
            reinterpret_cast<Lock>(base + Offsets::HknpBSWorld_MarkForRead)(physics);
        }
        reinterpret_cast<CastRay>(base + Offsets::HknpWorld_CastRay)(physics, &query, &closest);
        if (needLock) {
            reinterpret_cast<Lock>(base + Offsets::HknpBSWorld_UnmarkForRead)(physics);
        }
        context = previous;
        hit = closest.hit;
        layer = hit ? (closest.hitBody[0xC] & 0x7F) : 0;
        point = closest.hit ? start + (end - start) * closest.fraction : end;
        return !closest.hit || (closest.fraction >= 0.0F && closest.fraction <= 1.0F);
    }
}
