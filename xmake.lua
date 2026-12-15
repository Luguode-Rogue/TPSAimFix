set_project("TPSAimFix")
set_version("0.7.2")
set_languages("c++20")
set_arch("x64")
set_warnings("allextra")

add_rules("mode.debug", "mode.release")

option("dev_overlay")
    set_default(false)
option_end()

target("TPSAimFix")
    set_kind("shared")
    if has_config("dev_overlay") then
        add_files("src/main.cpp", "src/DebugOverlay.cpp")
        add_files("third_party/imgui/imgui.cpp", "third_party/imgui/imgui_demo.cpp",
            "third_party/imgui/imgui_draw.cpp", "third_party/imgui/imgui_tables.cpp",
            "third_party/imgui/imgui_widgets.cpp",
            "third_party/imgui/backends/imgui_impl_dx11.cpp",
            "third_party/imgui/backends/imgui_impl_win32.cpp")
        add_includedirs("third_party/imgui", "third_party/imgui/backends")
        add_syslinks("d3d11", "dxgi")
    else
        add_files("src/Correction.cpp", "src/Settings.cpp", "src/Preview.cpp", "src/Hud.cpp")
    end
    add_headerfiles("src/**.h")
    add_includedirs("src")
    add_syslinks("kernel32", "user32", "advapi32")
    add_cxxflags("/utf-8", { force = true })
    set_prefixname("")
