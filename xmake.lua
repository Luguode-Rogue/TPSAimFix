set_xmakever("3.0.0")
set_languages("c++23")
set_arch("x64")
set_runtimes("MT")
add_rules("mode.releasedbg")
includes("vendor/commonlibf4")
set_project("TPSAimFix")
set_version("0.8.0")

target("TPSAimFix")
    set_kind("shared")
    add_syslinks("user32")
    add_deps("commonlibf4")
    add_files("Plugin.cpp", "src/*.cpp")
    set_targetdir("dist/F4SE/Plugins")
    add_cxxflags("/utf-8", {force=true})
    if is_plat("windows") then
        add_shflags("/PDBALTPATH:TPSAimFix.pdb", {force=true})
    end
