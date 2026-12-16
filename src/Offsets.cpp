#include "Offsets.h"
#include "pch.h"

#include <REL/Relocation.h>
#include <RE/IDs.h>

#include "Log.h"

#include <cstring>

namespace
{
    struct VersionTable
    {
        std::uintptr_t launch;
        std::uintptr_t setOrigin;
        std::uintptr_t aimAngles;
        std::uintptr_t rayCastWorld;
        std::uintptr_t getEquippedWeapon;
        std::uintptr_t getFireNode;
        std::uintptr_t qFreeRotation;
        std::uintptr_t getFireConeRadius;
        std::uintptr_t fire;
        std::uintptr_t hknpCastRay;
        std::uintptr_t markForRead;
        std::uintptr_t unmarkForRead;
        std::uintptr_t filters;
        std::uintptr_t scale;
        std::uintptr_t tlsIndex;
        std::uintptr_t originOffsetVector;
    };

    // Columns: 1.10.163 (OG), 1.10.984 (NG), 1.11.221 (AE), 1.11.240 (AE).
    // Every custom address was located from the matching executable and verified
    // against the structure / call pattern the plugin relies on.
    constexpr VersionTable kTables[4] = {
        // OG 1.10.163
        {
            0x00FCA260, 0x00FCADA0, 0x010B8990, 0x00822D90,
            0x00713BF0, 0x00D979B0, 0x0124A670, 0x00842F40,
            0x0034D490, 0x0151FC50, 0x01D6D8D0, 0x01D6D8F0,
            0x058E0AD8, 0x05A58970, 0x067347B4, 0x05C08E30,
        },
        // NG 1.10.984
        {
            0x00DBC0B0, 0x00DBCD70, 0x00E74D70, 0x007C9350,
            0x00C3B330, 0x00BFCB90, 0x00FA0FA0, 0x007E3560,
            0x00425860, 0x0118AB60, 0x01757D90, 0x01757DB0,
            0x02E75E80, 0x02275D78, 0x03CB76C8, 0x031921C0,
        },
        // AE 1.11.221
        {
            0x00E41E50, 0x00E42B10, 0x00EFA980, 0x0081CAD0,
            0x00CC0F70, 0x00C827D0, 0x01026B90, 0x00836CE0,
            0x00479690, 0x012A4EB0, 0x01872BA0, 0x01872BC0,
            0x030ED340, 0x02460414, 0x03E5C6D8, 0x03438060,
        },
        // AE 1.11.240
        {
            0x00E421E0, 0x00E42EA0, 0x00EFAD10, 0x0081CDE0,
            0x00CC1300, 0x00C82B60, 0x01026F20, 0x00836FF0,
            0x004799B0, 0x012A51D0, 0x01873060, 0x01873080,
            0x030F83C0, 0x02468474, 0x03E73018, 0x034484E0,
        },
    };

    constexpr std::uint8_t kLockThunkPrefix[] = { 0x48, 0x81, 0xC1, 0xD8, 0x06, 0x00, 0x00, 0xE9 };

    int SelectTable()
    {
        const auto ver = F4SE::GetRuntimeVersion();
        if (ver.major() != 1) {
            return -1;
        }
        if (ver.minor() == 10 && ver.patch() == 163) {
            return 0;
        }
        if (ver.minor() == 10 && ver.patch() == 984) {
            return 1;
        }
        if (ver.minor() == 11 && ver.patch() == 221) {
            return 2;
        }
        if (ver.minor() == 11 && ver.patch() == 240) {
            return 3;
        }
        return -1;
    }

    std::uintptr_t ToRva(const REL::VariantID& a_id, std::uintptr_t a_base)
    {
        return a_id.address() - a_base;
    }
}

namespace Offsets
{
    bool Resolve()
    {
        const int index = SelectTable();
        if (index < 0) {
            Log("TPSAimFix error: unsupported runtime %s", F4SE::GetRuntimeVersion().string().c_str());
            return false;
        }

        const auto base = REX::FModule::GetExecutingModule().GetBaseAddress();
        if (!base) {
            return false;
        }

        // Addresses with stable CommonLibF4 IDs.
        // OG GameReferences.cpp uses +5AA4388, not the generic ID 412034 (+59D6FD0).
        g_player = index == 0
            ? REL::ID(303410).address() - base
            : ToRva(RE::ID::PlayerCharacter::Singleton, base);
        g_playerCamera = ToRva(RE::ID::PlayerCamera::Singleton, base);
        g_ui = ToRva(RE::ID::UI::Singleton, base);
        Cell_GetbhkWorld = ToRva(RE::ID::TESObjectCELL::GetbhkWorld, base);
        // OG F4SE 0.6.23 GameHandle.cpp and 0.7.3 use +AB60 (ID 542603).
        // The generic CommonLib OG mapping instead resolves to +AC90.
        LookupREFRByHandle = index == 0
            ? REL::ID(542603).address() - base
            : ToRva(RE::ID::BSPointerHandle::BSPointerHandleManagerInterface::GetSmartPointer, base);

        GFx_ObjectAddRef = ToRva(Scaleform::ID::GFx::Value::ObjectAddRef, base);
        GFx_ObjectRelease = ToRva(Scaleform::ID::GFx::Value::ObjectRelease, base);
        GFx_GetMember = ToRva(Scaleform::ID::GFx::Value::GetMember, base);
        GFx_SetMember = ToRva(Scaleform::ID::GFx::Value::SetMember, base);
        GFx_Invoke = ToRva(Scaleform::ID::GFx::Value::Invoke, base);

        // Havok vtables use version-stable VTABLE IDs.
        HknpVtbl_CustomCollisionFilter = REL::ID(1200668).address() - base;
        HknpVtbl_ClosestHitCollector = REL::ID(977037).address() - base;

        const auto& t = kTables[index];
        Projectile_Launch = t.launch;
        LaunchDataFill = t.setOrigin;
        DirectionToAngles = t.aimAngles;
        RayCastWorld = t.rayCastWorld;
        GetEquippedWeapon = t.getEquippedWeapon;
        GetFireNode = t.getFireNode;
        QFreeRotationMode = t.qFreeRotation;
        GetFireConeRadius = t.getFireConeRadius;
        HknpWorld_CastRay = t.hknpCastRay;
        HknpBSWorld_MarkForRead = t.markForRead;
        HknpBSWorld_UnmarkForRead = t.unmarkForRead;
        ShotTrace_Filters = t.filters;
        ShotTrace_Scale = t.scale;
        ShotTrace_TlsIndex = t.tlsIndex;
        OriginOffsetVector = t.originOffsetVector;

        // Locate the two call sites inside Fire at runtime: the call to
        // SetOriginAndDirection (fill) and the call to Projectile::Launch.
        const auto fireAddr = base + t.fire;
        const auto fillTarget = base + LaunchDataFill;
        const auto launchTarget = base + Projectile_Launch;
        constexpr std::size_t scanLength = 0x2000;

        std::uintptr_t fillSite = 0;
        std::uintptr_t launchSite = 0;
        std::size_t fillCount = 0;
        std::size_t launchCount = 0;
        const auto* bytes = reinterpret_cast<const std::uint8_t*>(fireAddr);
        for (std::size_t i = 0; i + 5 <= scanLength; ++i) {
            if (bytes[i] != 0xE8) {
                continue;
            }
            const auto rel = *reinterpret_cast<const std::int32_t*>(bytes + i + 1);
            const auto target = fireAddr + i + 5 + static_cast<std::intptr_t>(rel);
            if (target == fillTarget) {
                fillSite = fireAddr + i;
                ++fillCount;
            } else if (target == launchTarget) {
                launchSite = fireAddr + i;
                ++launchCount;
            }
        }
        if (fillCount != 1 || launchCount != 1 || launchSite <= fillSite) {
            Log("TPSAimFix error: fire call sites unresolved (fill=%zu launch=%zu)", fillCount, launchCount);
            return false;
        }
        const auto* site = reinterpret_cast<const std::uint8_t*>(fillSite);
        if (site[5] != 0x84 || site[6] != 0xC0 || site[7] != 0x75) {
            Log("TPSAimFix error: unexpected byte pattern after fill call at +%llX", static_cast<unsigned long long>(fillSite - base));
            return false;
        }
        PlayerFillCall = fillSite - base;
        PlayerWeaponFireReturn = (launchSite + 5) - base;

        // Configure-space thunks: markForRead / unmarkForRead on hknpBSWorld.
        const auto* lockThunk = reinterpret_cast<const std::uint8_t*>(base + HknpBSWorld_MarkForRead);
        const auto* unlockThunk = reinterpret_cast<const std::uint8_t*>(base + HknpBSWorld_UnmarkForRead);
        if (std::memcmp(lockThunk, kLockThunkPrefix, sizeof(kLockThunkPrefix)) != 0 ||
            std::memcmp(unlockThunk, kLockThunkPrefix, sizeof(kLockThunkPrefix)) != 0) {
            Log("TPSAimFix error: hknpBSWorld lock thunks do not match");
            return false;
        }

        return true;
    }
}
