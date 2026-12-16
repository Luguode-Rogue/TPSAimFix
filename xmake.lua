local plugin_name = "TPSAimFix"

target(plugin_name)
    add_rules("commonlibf4.plugin", {
        author = "Luguode-Rogue",
        description = "Third-person aim fix with NG/AE runtime support"
    })
    add_deps("commonlibf4")
    add_files("Plugin.cpp", "src/**.cpp")
    add_defines("NOMINMAX")
    add_syslinks("user32")
