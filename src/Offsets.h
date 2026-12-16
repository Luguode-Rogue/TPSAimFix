#pragma once

#include <cstddef>
#include <cstdint>

// Runtime-resolved addresses (RVAs relative to Fallout4.exe's load base).
// Supported runtimes: 1.10.163 (OG), 1.10.984 (NG), 1.11.221 (AE), 1.11.240 (AE).
// Resolve() fills every address below for the running executable; it returns
// false when the runtime is unsupported or a hook site cannot be verified.
namespace Offsets
{
    inline std::uintptr_t g_player{};
    inline std::uintptr_t g_playerCamera{};
    inline std::uintptr_t g_ui{};

    inline std::uintptr_t Projectile_Launch{};
    inline std::uintptr_t PlayerWeaponFireReturn{};
    inline std::uintptr_t LookupREFRByHandle{};

    inline std::uintptr_t PlayerFillCall{};
    inline std::uintptr_t LaunchDataFill{};
    inline std::uintptr_t DirectionToAngles{};

    inline std::uintptr_t Cell_GetbhkWorld{};
    inline std::uintptr_t RayCastWorld{};

    // Preview / HUD helpers.
    inline std::uintptr_t GetEquippedWeapon{};
    inline std::uintptr_t GetFireNode{};
    inline std::uintptr_t QFreeRotationMode{};
    inline std::uintptr_t GetFireConeRadius{};
    inline std::uintptr_t OriginOffsetVector{};

    // Physics query internals replicated by ShotTrace.
    inline std::uintptr_t HknpVtbl_CustomCollisionFilter{};
    inline std::uintptr_t HknpVtbl_ClosestHitCollector{};
    inline std::uintptr_t HknpWorld_CastRay{};
    inline std::uintptr_t HknpBSWorld_MarkForRead{};
    inline std::uintptr_t HknpBSWorld_UnmarkForRead{};
    inline std::uintptr_t ShotTrace_Filters{};
    inline std::uintptr_t ShotTrace_Scale{};
    inline std::uintptr_t ShotTrace_TlsIndex{};

    // Scaleform GFx Value object interface.
    inline std::uintptr_t GFx_ObjectAddRef{};
    inline std::uintptr_t GFx_ObjectRelease{};
    inline std::uintptr_t GFx_GetMember{};
    inline std::uintptr_t GFx_SetMember{};
    inline std::uintptr_t GFx_Invoke{};

    bool Resolve();

    // Layouts below are identical across the supported runtimes.

    constexpr std::uintptr_t Off_REFR_parentCell = 0x00B8;
    constexpr std::uintptr_t Off_REFR_pos = 0x00D0;
    constexpr std::uintptr_t Off_Form_formID = 0x14;
    constexpr std::uintptr_t Off_BGSProjectile_flags = 0xC0;
    constexpr std::uintptr_t Off_BGSProjectile_range = 0xCC;

    constexpr std::uintptr_t Off_PlayerCamera_cameraNode = 0x0020;
    constexpr std::uintptr_t Off_PlayerCamera_currentState = 0x0028;
    constexpr std::uintptr_t Off_PlayerCamera_cameraStates = 0x00E0;
    constexpr std::size_t CameraStateCount = 13;
    constexpr int CameraState_ThirdPerson1 = 7;
    constexpr int CameraState_ThirdPerson2 = 8;

    constexpr std::size_t Vtbl_TESCameraState_GetRotation = 0x0C;
    constexpr std::size_t Vtbl_Actor_GetHeading = 0xC7;
    constexpr std::size_t Vtbl_Actor_GetEyeHeading = 0xE5;
    constexpr std::size_t Vtbl_Actor_GetEyeAngles = 0xE6;
    constexpr std::size_t Vtbl_Actor_GetEyeVector = 0xE7;
    constexpr std::size_t Vtbl_Projectile_ProcessImpacts = 0xD0;
    constexpr std::size_t Vtbl_Projectile_AddImpact = 0xE4;
    constexpr std::size_t Vtbl_Projectile_HandleHits = 0xE5;

    constexpr std::uintptr_t Off_NiNode_children = 0x0128;
    constexpr std::uintptr_t Off_NiNode_childCount = 0x0132;
    constexpr std::uintptr_t Off_NiAVObject_worldTransform = 0x0070;
    constexpr std::uintptr_t Off_NiTransform_pos = 0x0030;
    constexpr std::uintptr_t Off_NiCamera_viewFrustum = 0x0160;

    constexpr std::uintptr_t Off_UI_menuStack = 0x0190;
    constexpr std::uintptr_t Off_UI_menuStackCount = 0x01A0;
    constexpr std::uintptr_t Off_IMenu_movie = 0x0040;
    constexpr std::uintptr_t Off_IMenu_menuName = 0x0050;
    constexpr std::uintptr_t Off_Movie_root = 0x0018;

    // hknpClosestHitCollector::Reset is vtable slot 2.
    constexpr std::size_t Vtbl_HknpClosestHitCollector_Reset = 2;
}
