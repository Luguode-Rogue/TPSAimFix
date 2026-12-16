# TPSAimFix 0.8.0 测试版 · CommonLibF4

第三人称瞄准修正，减少第三人称准星与落点偏差。内置简体中文、英文和俄文 MCM 设置界面。

[下载 0.8.0 测试包](Packages/TPSAimFix-0.8.0-CommonLibF4-OG-NG-AE.zip) · [Nexus 版本](https://www.nexusmods.com/fallout4/mods/112604?tab=files) · [GitHub](https://github.com/Luguode-Rogue/TPSAimFix) · [原版源码](https://github.com/Luguode-Rogue/TPSAimFix/tree/main)

目标运行时为 Windows x64《辐射 4》1.10.163（OG）、1.10.984（NG）、1.11.221 和 1.11.240（AE）。请安装与游戏版本匹配的 F4SE 和 Address Library for F4SE Plugins，菜单需要 MCM。四个版本均待实机验收。

保留 0.7.3 的三语菜单与默认设置。多版本适配由 [passed111 在 PR #1](https://github.com/Luguode-Rogue/TPSAimFix/pull/1) 贡献。请勿同时启用旧版 DLL。

## 迁移范围

插件入口、版本识别与模块基址改用 [Dear-Modding-FO4/CommonLibF4](https://github.com/Dear-Modding-FO4/commonlibf4/tree/c6f81190cfba97e83751748bcef41dbaf831808a)。使用 CommonLibF4 管理分支内存、任务、消息及 Scaleform 注册。需要 MCM。保留原有双准星和轨迹设置，详见 [使用说明](README.zh-CN.md)。

自定义地址按运行版本选择：OG 保持原有地址，NG/AE 使用运行版本偏移表；带 CommonLibF4 ID 的地址从版本地址库解析。CommonLibF4 静态链接，无需单独安装该库。

## 从源码构建

使用带 C++23 支持的 MSVC x64、Windows SDK、xmake 3.x 和 PowerShell 7.4 或更新版。首次配置需要下载依赖。克隆 commonlibf4 分支后，在仓库根目录初始化固定版本的子模块。

    git submodule update --init --recursive


运行以下命令。构建脚本只写入本工程，在 Packages 生成带配置和说明的 ZIP。

    pwsh -File ./build.ps1

依赖许可及例外条款见 vendor/commonlibf4 及其 lib/commonlib-shared 目录中的 LICENSE、EXCEPTIONS。构建包附带这些文件。源码见 https://github.com/Luguode-Rogue/TPSAimFix/tree/commonlibf4 。
