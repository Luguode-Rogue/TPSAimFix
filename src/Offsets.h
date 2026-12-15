#pragma once

#include <cstdint>

// Fallout 4 1.10.163.0 / F4SE 0.6.23 only.
// RVAs are relative to Fallout4.exe's load base.
namespace Offsets
{
    constexpr std::uintptr_t g_player = 0x05AA4388;
    constexpr std::uintptr_t g_playerCamera = 0x058CEB28;
    constexpr std::uintptr_t g_ui = 0x058D0898;

    constexpr std::uintptr_t Projectile_Launch = 0x00FCA260;
    constexpr std::uintptr_t PlayerWeaponFireReturn = 0x0034D983;
    constexpr std::uintptr_t LookupREFRByHandle = 0x0000AB60;

    // Local disassembly: 0xFCADA0 writes the pre-spread angles at launchData+0x4C/+0x50.
    // 0x8424E0 consumes those angles and writes the per-pellet spread arrays.
    constexpr std::uintptr_t PlayerFillCall = 0x0034D656;
    constexpr std::uintptr_t LaunchDataFill = 0x00FCADA0;
    constexpr std::uintptr_t DirectionToAngles = 0x010B8990;
    constexpr std::uintptr_t SpreadArrayBuild = 0x008424E0;

    constexpr std::uintptr_t Cell_GetbhkWorld = 0x003B49A0;
    constexpr std::uintptr_t RayCastWorld = 0x00822D90;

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

    // 20 bytes at Projectile_Launch; verified against the local exe.
    inline constexpr std::uint8_t LaunchPrologue[] = {
        0x4C, 0x8B, 0xDC,
        0x49, 0x89, 0x4B, 0x08,
        0x53, 0x57, 0x41, 0x54, 0x41, 0x56,
        0x48, 0x81, 0xEC, 0xA8, 0x00, 0x00, 0x00
    };

    // First 14 bytes of LookupREFRByHandle; verified against the local exe.
    inline constexpr std::uint8_t LookupPrologue[] = {
        0x48, 0x89, 0x5C, 0x24, 0x10,
        0x48, 0x89, 0x6C, 0x24, 0x18,
        0x48, 0x89, 0x74, 0x24, 0x20
    };
}
