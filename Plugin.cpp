#include <F4SE/Impl/PCH.h>
#include <F4SE/API.h>
#include <F4SE/Interfaces.h>
#include <F4SE/Version.h>

#include "src/Offsets.h"
#include "src/Log.h"

// NG and AE inspect this export before calling Load. Our custom layouts
// require an exact runtime match, even with Address Library installed.
F4SE_PLUGIN_VERSION = []() noexcept {
    F4SE::PluginVersionData v{};
    v.PluginName("TPSAimFix");
    v.AuthorName("Luguode-Rogue");
    v.PluginVersion({0, 8, 0, 0});
    v.CompatibleVersions({F4SE::RUNTIME_1_10_163, F4SE::RUNTIME_1_10_984,
                          F4SE::RUNTIME_1_11_221, F4SE::RUNTIME_1_11_240});
    return v;
}();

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
        *info = { F4SE::PluginInfo::kVersion, "TPSAimFix", 15 };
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
    Log("TPSAimFix 0.8.0 CommonLibF4 runtime=%s", api->RuntimeVersion().string().c_str());
    if (!Offsets::Resolve()) {
        return false;
    }
    return StartPlugin();
}
