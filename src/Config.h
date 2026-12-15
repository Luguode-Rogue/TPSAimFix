#pragma once

#include "pch.h"

#include <cmath>
#include <cstdlib>

struct Config
{
    bool applyCorrection{ false };
    bool diagnostic{ true };
    int maxLogShots{ 200 };
    float effectiveRange{ 10000.0F };
    float safeHeight{ 60.0F };

    // Every interface below is unverified on the local runtime. They stay off unless a
    // reviewer explicitly opts in; the default diagnostic path only reads LaunchData.
    bool enableUnverifiedHud{ false };
    bool enableUnverifiedCamera{ false };
    bool enableUnverifiedPhysics{ false };
    bool enableUnverifiedImpacts{ false };
    bool enableDebugOverlay{ false };
};

inline float ReadFloat(const wchar_t* key, float fallback)
{
    wchar_t buffer[64]{};
    ::GetPrivateProfileStringW(L"TPSAimFix", key, L"", buffer, 64, L"Data\\F4SE\\Plugins\\TPSAimFix.ini");
    if (buffer[0] == L'\0') {
        return fallback;
    }
    return static_cast<float>(_wtof(buffer));
}

inline Config LoadConfig()
{
    Config config;
    const wchar_t* path = L"Data\\F4SE\\Plugins\\TPSAimFix.ini";
    config.applyCorrection = ::GetPrivateProfileIntW(L"TPSAimFix", L"bApplyCorrection", 0, path) != 0;
    config.diagnostic = ::GetPrivateProfileIntW(L"TPSAimFix", L"bDiagnostic", 1, path) != 0;
    config.maxLogShots = static_cast<int>(::GetPrivateProfileIntW(L"TPSAimFix", L"iMaxLogShots", 200, path));
    config.effectiveRange = ReadFloat(L"fEffectiveRange", config.effectiveRange);
    config.safeHeight = ReadFloat(L"fSafeHeight", config.safeHeight);
    config.enableUnverifiedHud = ::GetPrivateProfileIntW(
        L"TPSAimFix", L"bEnableUnverifiedHud", 0, path) != 0;
    config.enableUnverifiedCamera = ::GetPrivateProfileIntW(
        L"TPSAimFix", L"bEnableUnverifiedCamera", 0, path) != 0;
    config.enableUnverifiedPhysics = ::GetPrivateProfileIntW(
        L"TPSAimFix", L"bEnableUnverifiedPhysics", 0, path) != 0;
    config.enableUnverifiedImpacts = ::GetPrivateProfileIntW(
        L"TPSAimFix", L"bEnableUnverifiedImpacts", 0, path) != 0;
    config.enableDebugOverlay = ::GetPrivateProfileIntW(
        L"TPSAimFix", L"bEnableDebugOverlay", 0, path) != 0;

    if (config.maxLogShots < 0) {
        config.maxLogShots = 0;
    }
    if (!std::isfinite(config.effectiveRange) || config.effectiveRange <= 0.0F) {
        config.effectiveRange = 10000.0F;
    }
    if (!std::isfinite(config.safeHeight) || config.safeHeight <= 0.0F) {
        config.safeHeight = 60.0F;
    }
    return config;
}
