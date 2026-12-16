#include <F4SE/Impl/PCH.h>
#include <F4SE/API.h>
#include <F4SE/Interfaces.h>
#include <F4SE/Version.h>

#include "src/Offsets.h"

static bool supported(const F4SE::QueryInterface* api)
{
    if (!api || api->IsEditor()) {
        return false;
    }
    const auto version = api->RuntimeVersion();
    return version == F4SE::RUNTIME_1_10_163 ||
           version == F4SE::RUNTIME_1_10_984 ||
           version == F4SE::RUNTIME_1_11_221 ||
           version == F4SE::RUNTIME_1_11_240;
}

extern "C" __declspec(dllexport) bool F4SEPlugin_Query(const F4SE::QueryInterface* api, F4SE::PluginInfo* info)
{
    if (info) {
        *info = { F4SE::PluginInfo::kVersion, "TPSAimFix", 14 };
    }
    return supported(api);
}

bool StartPlugin();

extern "C" __declspec(dllexport) bool F4SEPlugin_Load(const F4SE::LoadInterface* api)
{
    if (!supported(api)) {
        return false;
    }
    F4SE::Init(api, F4SE::InitInfo{ .log = false, .hook = false });
    if (!Offsets::Resolve()) {
        return false;
    }
    return StartPlugin();
}
