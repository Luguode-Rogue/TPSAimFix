#pragma once

#include "pch.h"
#include "VecMath.h"
#include "Offsets.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace Engine
{
    inline std::uintptr_t Base()
    {
        static const auto base = REX::FModule::GetExecutingModule().GetBaseAddress();
        return base;
    }

    inline Vec3 ReadVec3(const void* address)
    {
        const auto* p = static_cast<const float*>(address);
        return { p[0], p[1], p[2] };
    }

    inline std::uint32_t FormId(void* form)
    {
        __try {
            if (!form) {
                return 0;
            }
            return *reinterpret_cast<const std::uint32_t*>(
                reinterpret_cast<std::uintptr_t>(form) + Offsets::Off_Form_formID);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
    }

    struct LaunchDataView
    {
        Vec3 origin;              // 0x00
        Vec3 contactNormal;       // 0x0C
        void* projectileBase;     // 0x18
        void* shooter;            // 0x20
        void* combatCtrl;         // 0x28
        void* weapon[2];          // 0x30
        void* ammo;               // 0x40
        std::uint32_t equipIndex; // 0x48
        float zAngle;             // 0x4C
        float xAngle;             // 0x50
        float yAngle;             // 0x54
    };
    static_assert(offsetof(LaunchDataView, origin) == 0x00);
    static_assert(offsetof(LaunchDataView, projectileBase) == 0x18);
    static_assert(offsetof(LaunchDataView, shooter) == 0x20);
    static_assert(offsetof(LaunchDataView, zAngle) == 0x4C);
    static_assert(offsetof(LaunchDataView, xAngle) == 0x50);
    static_assert(offsetof(LaunchDataView, yAngle) == 0x54);

    inline Vec3 DirectionFromAngles(float z, float x)
    {
        const float cp = std::cos(x);
        return { std::sin(z) * cp, std::cos(z) * cp, -std::sin(x) };
    }

    inline void AnglesFromDirection(const Vec3& direction, float& z, float& x)
    {
        const Vec3 d = Normalize(direction);
        z = std::atan2(d.x, d.y);
        x = std::asin(std::max(-1.0F, std::min(1.0F, -d.z)));
    }

    inline void* Player()
    {
        __try {
            return *reinterpret_cast<void**>(Base() + Offsets::g_player);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    inline void* CurrentCameraState()
    {
        __try {
            void* camera = *reinterpret_cast<void**>(Base() + Offsets::g_playerCamera);
            if (!camera) {
                return nullptr;
            }
            return *reinterpret_cast<void**>(
                reinterpret_cast<std::uintptr_t>(camera) + Offsets::Off_PlayerCamera_currentState);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    inline int CameraStateIndex()
    {
        __try {
            void* camera = *reinterpret_cast<void**>(Base() + Offsets::g_playerCamera);
            if (!camera) {
                return -1;
            }
            const std::uintptr_t cameraAddr = reinterpret_cast<std::uintptr_t>(camera);
            void* current = *reinterpret_cast<void**>(cameraAddr + Offsets::Off_PlayerCamera_currentState);
            if (!current) {
                return -1;
            }
            auto** states = reinterpret_cast<void**>(cameraAddr + Offsets::Off_PlayerCamera_cameraStates);
            for (std::size_t i = 0; i < Offsets::CameraStateCount; ++i) {
                if (states[i] == current) {
                    return static_cast<int>(i);
                }
            }
            return -1;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return -1;
        }
    }

    struct CameraInfo
    {
        Vec3 eye{};
        Vec3 right{};
        Vec3 forward{};
        Vec3 up{};
        Vec4 frustum{}; // left, right, top, bottom
    };

    struct QuatView
    {
        float w{}; // NiQuaternion: w first
        float x{};
        float y{};
        float z{};
    };
    static_assert(sizeof(QuatView) == 0x10);

    inline bool Finite(const QuatView& q)
    {
        return std::isfinite(q.w) && std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z);
    }

    // Same component formula as F4SE 0.6.23 NiQuaternion::operator*(NiPoint3).
    inline Vec3 RotateByQuat(const QuatView& q, const Vec3& pt)
    {
        return {
            q.w * q.w * pt.x + 2.0F * q.y * q.w * pt.z - 2.0F * q.z * q.w * pt.y +
                q.x * q.x * pt.x + 2.0F * q.y * q.x * pt.y + 2.0F * q.z * q.x * pt.z -
                q.z * q.z * pt.x - q.y * q.y * pt.x,
            2.0F * q.x * q.y * pt.x + q.y * q.y * pt.y + 2.0F * q.z * q.y * pt.z +
                2.0F * q.w * q.z * pt.x - q.z * q.z * pt.y + q.w * q.w * pt.y -
                2.0F * q.x * q.w * pt.z - q.x * q.x * pt.y,
            2.0F * q.x * q.z * pt.x + 2.0F * q.y * q.z * pt.y + q.z * q.z * pt.z -
                2.0F * q.w * q.y * pt.x - q.y * q.y * pt.z + 2.0F * q.w * q.x * pt.y -
                q.x * q.x * pt.z + q.w * q.w * pt.z
        };
    }

    inline bool GetCameraStateRotation(void* state, QuatView& out)
    {
        __try {
            if (!state) {
                return false;
            }
            auto** vtbl = *reinterpret_cast<void***>(state);
            if (!vtbl || !vtbl[Offsets::Vtbl_TESCameraState_GetRotation]) {
                return false;
            }
            auto getRotation = reinterpret_cast<void (*)(void*, QuatView&)>(
                vtbl[Offsets::Vtbl_TESCameraState_GetRotation]);
            QuatView q{};
            getRotation(state, q);
            if (!Finite(q)) {
                return false;
            }
            out = q;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // 1.10-era Actor virtual candidates. They are read-only getters, but their role as the
    // unspread launch baseline is NOT proven; the log labels them as unverified candidates.
    struct AimCandidates
    {
        float heading{};
        float eyeHeading{};
        float eyeLooking{};
        bool headingOk{};
        bool eyeHeadingOk{};
        bool eyeAnglesOk{};
        Vec3 eyeOriginWithCamera{};
        Vec3 eyeDirectionWithCamera{};
        Vec3 eyeOriginNoCamera{};
        Vec3 eyeDirectionNoCamera{};
        bool eyeVectorWithCameraOk{};
        bool eyeVectorNoCameraOk{};
    };

    inline bool GetActorAimCandidates(void* actor, AimCandidates& out)
    {
        __try {
            if (!actor) {
                return false;
            }
            auto** vtbl = *reinterpret_cast<void***>(actor);
            if (!vtbl) {
                return false;
            }

            AimCandidates result{};

            auto getHeading = reinterpret_cast<float (*)(void*)>(
                vtbl[Offsets::Vtbl_Actor_GetHeading]);
            if (getHeading) {
                result.heading = getHeading(actor);
                result.headingOk = std::isfinite(result.heading);
            }

            auto getEyeHeading = reinterpret_cast<float (*)(void*)>(
                vtbl[Offsets::Vtbl_Actor_GetEyeHeading]);
            if (getEyeHeading) {
                result.eyeHeading = getEyeHeading(actor);
                result.eyeHeadingOk = std::isfinite(result.eyeHeading);
            }

            auto getEyeAngles = reinterpret_cast<void (*)(void*, float&, float&)>(
                vtbl[Offsets::Vtbl_Actor_GetEyeAngles]);
            if (getEyeAngles) {
                getEyeAngles(actor, result.eyeHeading, result.eyeLooking);
                result.eyeAnglesOk = std::isfinite(result.eyeHeading) && std::isfinite(result.eyeLooking);
            }

            auto getEyeVector = reinterpret_cast<void (*)(void*, Vec3&, Vec3&, bool)>(
                vtbl[Offsets::Vtbl_Actor_GetEyeVector]);
            if (getEyeVector) {
                getEyeVector(actor, result.eyeOriginWithCamera, result.eyeDirectionWithCamera, true);
                result.eyeVectorWithCameraOk = Finite(result.eyeOriginWithCamera) &&
                    Finite(result.eyeDirectionWithCamera) && Length(result.eyeDirectionWithCamera) > 0.0F;
                getEyeVector(actor, result.eyeOriginNoCamera, result.eyeDirectionNoCamera, false);
                result.eyeVectorNoCameraOk = Finite(result.eyeOriginNoCamera) &&
                    Finite(result.eyeDirectionNoCamera) && Length(result.eyeDirectionNoCamera) > 0.0F;
            }

            out = result;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // The player camera root uses game axes. Its NiCamera child also carries
    // the renderer's basis conversion and is only needed for projection data.
    inline bool ReadSightLine(Vec3& eye, Vec3& forward)
    {
        const auto camera = *reinterpret_cast<const std::uintptr_t*>(Base() + Offsets::g_playerCamera);
        if (!camera) {
            return false;
        }
        const auto node = *reinterpret_cast<const std::uintptr_t*>(camera + Offsets::Off_PlayerCamera_cameraNode);
        if (!node) {
            return false;
        }
        const auto world = node + Offsets::Off_NiAVObject_worldTransform;
        eye = ReadVec3(reinterpret_cast<const void*>(world + Offsets::Off_NiTransform_pos));
        forward = Normalize(ReadVec3(reinterpret_cast<const void*>(world + 4 * sizeof(float))));
        return Finite(eye) && Length(forward) > 0.99F;
    }

    inline bool GetWorldCamera(CameraInfo& out)
    {
        __try {
            void* camera = *reinterpret_cast<void**>(Base() + Offsets::g_playerCamera);
            if (!camera) {
                return false;
            }
            const std::uintptr_t cameraAddr = reinterpret_cast<std::uintptr_t>(camera);
            auto* node = *reinterpret_cast<void**>(cameraAddr + Offsets::Off_PlayerCamera_cameraNode);
            if (!node) {
                return false;
            }
            const std::uintptr_t nodeAddr = reinterpret_cast<std::uintptr_t>(node);
            auto** children = *reinterpret_cast<void***>(nodeAddr + Offsets::Off_NiNode_children);
            const std::uint16_t count = *reinterpret_cast<std::uint16_t*>(nodeAddr + Offsets::Off_NiNode_childCount);
            if (!children || count == 0 || !children[0]) {
                return false;
            }

            const std::uintptr_t cam = reinterpret_cast<std::uintptr_t>(children[0]);
            const auto* rot = reinterpret_cast<const float*>(nodeAddr + Offsets::Off_NiAVObject_worldTransform);
            out.eye = ReadVec3(reinterpret_cast<const void*>(nodeAddr + Offsets::Off_NiAVObject_worldTransform + Offsets::Off_NiTransform_pos));

            // Fallout 4 stores the axes in the matrix rows: X right, Y forward, Z up.
            out.right = { rot[0], rot[1], rot[2] };
            out.forward = { rot[4], rot[5], rot[6] };
            out.up = { rot[8], rot[9], rot[10] };

            const auto* frustum = reinterpret_cast<const float*>(cam + Offsets::Off_NiCamera_viewFrustum);
            out.frustum = { frustum[0], frustum[1], frustum[2], frustum[3] };

            if (!Finite(out.eye) || !Finite(out.right) || !Finite(out.forward) || !Finite(out.up) || !Finite(out.frustum)) {
                return false;
            }
            if (out.frustum.x >= 0.0F || out.frustum.y <= 0.0F || out.frustum.z <= 0.0F || out.frustum.w >= 0.0F) {
                return false;
            }
            if (std::abs(Length(out.right) - 1.0F) > 0.05F ||
                std::abs(Length(out.forward) - 1.0F) > 0.05F ||
                std::abs(Length(out.up) - 1.0F) > 0.05F) {
                return false;
            }
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    struct ReticleInfo
    {
        double x{};
        double y{};
        double homeX{}; // always 0 until a verified center source exists
        double homeY{}; // always 0 until a verified center source exists
        bool homeValid{ false };
        double stageW{};
        double stageH{};
        bool viewportFallback{ false };
        bool ndcValid{ false };
        Vec3 ndc{};
        int pathIndex{ -1 };
    };

    using GetVariableFn = bool (*)(void* root, void* value, const char* path);

    inline bool GetNumber(void* root, const char* path, double& out)
    {
        __try {
            auto** vtbl = *reinterpret_cast<void***>(root);
            auto get = reinterpret_cast<GetVariableFn>(vtbl[0x32]);
            unsigned char value[0x20]{};
            if (!get(root, value, path)) {
                return false;
            }
            const std::uint32_t type = *reinterpret_cast<std::uint32_t*>(value + 0x08);
            if (type == 5) {
                out = *reinterpret_cast<double*>(value + 0x10);
                return true;
            }
            if (type == 3) {
                out = static_cast<double>(*reinterpret_cast<std::int32_t*>(value + 0x10));
                return true;
            }
            if (type == 4) {
                out = static_cast<double>(*reinterpret_cast<std::uint32_t*>(value + 0x10));
                return true;
            }
            return false;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    inline void* HudRoot()
    {
        __try {
            void* ui = *reinterpret_cast<void**>(Base() + Offsets::g_ui);
            if (!ui) {
                return nullptr;
            }
            const std::uintptr_t uiAddr = reinterpret_cast<std::uintptr_t>(ui);
            auto** entries = *reinterpret_cast<void***>(uiAddr + Offsets::Off_UI_menuStack);
            const std::uint32_t count = *reinterpret_cast<std::uint32_t*>(uiAddr + Offsets::Off_UI_menuStackCount);
            for (std::uint32_t i = 0; entries && i < count && i < 64; ++i) {
                auto* menu = static_cast<unsigned char*>(entries[i]);
                if (!menu) {
                    continue;
                }
                const char* name = *reinterpret_cast<const char**>(menu + Offsets::Off_IMenu_menuName);
                if (!name || std::strcmp(name, "HUDMenu") != 0) {
                    continue;
                }
                auto* movie = *reinterpret_cast<unsigned char**>(menu + Offsets::Off_IMenu_movie);
                return movie ? *reinterpret_cast<void**>(movie + Offsets::Off_Movie_root) : nullptr;
            }
            return nullptr;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    inline bool ReadReticle(ReticleInfo& out)
    {
        static const char* paths[] = {
            "root.CenterGroup_mc.HUDCrosshair_mc",
            "root.HUDCrosshair_mc"
        };

        void* root = HudRoot();
        if (!root) {
            return false;
        }

        ReticleInfo result{};
        if (!GetNumber(root, "root.stage.width", result.stageW) ||
            !GetNumber(root, "root.stage.height", result.stageH) ||
            result.stageW < 100.0 || result.stageH < 100.0) {
            result.stageW = 1280.0;
            result.stageH = 720.0;
            result.viewportFallback = true;
        }

        char px[160];
        char py[160];
        for (int i = 0; i < 2; ++i) {
            std::snprintf(px, sizeof(px), "%s.x", paths[i]);
            std::snprintf(py, sizeof(py), "%s.y", paths[i]);
            if (!GetNumber(root, px, result.x) || !GetNumber(root, py, result.y)) {
                continue;
            }
            result.pathIndex = i;
            // A first crosshair sample is not a verified screen center. Until an
            // independent center source is validated, NDC is explicitly unavailable.
            result.homeValid = false;
            result.ndcValid = false;
            out = result;
            return true;
        }
        return false;
    }

    using GetWorldFn = void* (*)(void* cell);
    using RayCastWorldFn = bool (*)(void* world, const Vec3* from, Vec3* inOutTo);

    inline void* PlayerWorld(void* player)
    {
        __try {
            if (!player) {
                return nullptr;
            }
            void* cell = *reinterpret_cast<void**>(reinterpret_cast<std::uintptr_t>(player) + Offsets::Off_REFR_parentCell);
            if (!cell) {
                return nullptr;
            }
            auto getWorld = reinterpret_cast<GetWorldFn>(Base() + Offsets::Cell_GetbhkWorld);
            return getWorld(cell);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    inline bool Cast(void* world, const Vec3& from, const Vec3& to, Vec3& hit, bool& attempted)
    {
        attempted = false;
        __try {
            if (!world) {
                return false;
            }
            hit = to;
            attempted = true;
            auto rayCast = reinterpret_cast<RayCastWorldFn>(Base() + Offsets::RayCastWorld);
            return rayCast(world, &from, &hit);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            attempted = false;
            return false;
        }
    }

    inline Vec3 PlayerPosition(void* player)
    {
        __try {
            if (!player) {
                return {};
            }
            return ReadVec3(reinterpret_cast<const void*>(
                reinterpret_cast<std::uintptr_t>(player) + Offsets::Off_REFR_pos));
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return {};
        }
    }

    inline std::uint32_t ProjectileFlags(void* projectileBase)
    {
        __try {
            if (!projectileBase) {
                return 0;
            }
            return *reinterpret_cast<std::uint32_t*>(
                reinterpret_cast<std::uintptr_t>(projectileBase) + Offsets::Off_BGSProjectile_flags);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
    }

    inline float ProjectileRange(void* projectileBase)
    {
        __try {
            if (!projectileBase) {
                return 0.0F;
            }
            return *reinterpret_cast<float*>(
                reinterpret_cast<std::uintptr_t>(projectileBase) + Offsets::Off_BGSProjectile_range);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0.0F;
        }
    }

    // Projectile instance fields from CommonLibF4 67173f8 (1.10-era), read-only views.
    struct ProjectileState
    {
        Vec3 movementDirection{}; // 0x180
        Vec3 velocity{};          // 0x18C
        std::uint32_t shooterHandle{}; // 0x1A8
        void* vtable{};
        void* processImpactsFn{}; // vtable[0xD0]
        void* addImpactFn{};      // vtable[0xE4]
        void* handleHitsFn{};     // vtable[0xE5]
    };
    inline bool ReadProjectileState(void* projectile, ProjectileState& out)
    {
        __try {
            if (!projectile) {
                return false;
            }
            const std::uintptr_t p = reinterpret_cast<std::uintptr_t>(projectile);
            ProjectileState result{};
            result.movementDirection = ReadVec3(reinterpret_cast<const void*>(p + 0x180));
            result.velocity = ReadVec3(reinterpret_cast<const void*>(p + 0x18C));
            result.shooterHandle = *reinterpret_cast<const std::uint32_t*>(p + 0x1A8);
            if (!Finite(result.movementDirection) || !Finite(result.velocity) ||
                Length(result.movementDirection) <= 0.0F) {
                return false;
            }
            result.vtable = *reinterpret_cast<void**>(p);
            if (result.vtable) {
                auto** vtbl = static_cast<void**>(result.vtable);
                result.processImpactsFn = vtbl[Offsets::Vtbl_Projectile_ProcessImpacts];
                result.addImpactFn = vtbl[Offsets::Vtbl_Projectile_AddImpact];
                result.handleHitsFn = vtbl[Offsets::Vtbl_Projectile_HandleHits];
            }
            out = result;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    struct ImpactArrayView
    {
        void* data{};       // 0x00
        std::uint32_t capacity{}, padding{}, count{}; // BSTArray size at +0x10
    };
    static_assert(offsetof(ImpactArrayView, data) == 0x00);
    static_assert(offsetof(ImpactArrayView, count) == 0x10);

    struct ImpactDataView
    {
        Vec3 location{};          // 0x00
        Vec3 normal{};            // 0x0C
        std::uint64_t decalQuery{}; // 0x18
        void* collidee{};         // 0x20
        void* colObj{};           // 0x28
        void* materialType{};     // 0x30
        std::int32_t damageLimb{}; // 0x38
        std::int32_t collisionLayer{}; // 0x3C
        void* closestBone{};      // 0x40
        std::int32_t resultOverride{}; // 0x48
        float decalSize{};        // 0x4C
        std::uint32_t collisionShapeKey{}; // 0x50
        std::int16_t targetWorldObjectCount{}; // 0x54
        std::int16_t targetWorldObjectIndex{}; // 0x56
        bool processed{};         // 0x58
    };
    static_assert(sizeof(ImpactDataView) == 0x60);
    static_assert(offsetof(ImpactDataView, location) == 0x00);
    static_assert(offsetof(ImpactDataView, processed) == 0x58);

    inline bool ReadFirstImpact(void* projectile, void*& data, std::uint32_t& count,
        Vec3& location, bool& processed)
    {
        __try {
            if (!projectile) {
                return false;
            }
            const auto* array = reinterpret_cast<const ImpactArrayView*>(
                reinterpret_cast<std::uintptr_t>(projectile) + 0x110);
            data = array->data;
            count = array->count;
            if (count == 0 || count > array->capacity || !array->data) {
                return false;
            }
            const auto* impact = static_cast<const unsigned char*>(array->data);
            location = ReadVec3(impact + offsetof(ImpactDataView, location));
            processed = *reinterpret_cast<const bool*>(impact + offsetof(ImpactDataView, processed));
            return Finite(location);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
}
