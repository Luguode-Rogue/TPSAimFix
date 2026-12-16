# TPSAimFix 0.7.2 · CommonLibF4

第三人称瞄准修正，减少第三人称准星与落点偏差。

[下载 MO2 安装包](https://github.com/Luguode-Rogue/TPSAimFix/raw/refs/heads/commonlibf4/Packages/TPSAimFix-0.7.2-CommonLibF4-1.10.163.zip) · [原版源码](https://github.com/Luguode-Rogue/TPSAimFix/tree/main)

支持 Windows x64《辐射 4》1.10.163.0（OG）、1.10.984（NG）、1.11.221 与 1.11.240（AE），需配套对应版本 F4SE。请用 MO2 安装 Packages 下的 ZIP，避免同时启用旧版 DLL。

## 迁移范围

插件入口、版本识别与模块基址改用 [Dear-Modding-FO4/CommonLibF4](https://github.com/Dear-Modding-FO4/commonlibf4/tree/c6f81190cfba97e83751748bcef41dbaf831808a)。使用 CommonLibF4 管理分支内存、任务、消息及 Scaleform 注册。需要 MCM。保留原有双准星和轨迹设置，详见 [使用说明](README.zh-CN.md)。

自定义地址按运行版本选择：OG 保持原有地址，NG/AE 使用运行版本偏移表；带 CommonLibF4 ID 的地址仍从版本地址库解析。CommonLibF4 静态链接，无需单独安装该库。

## 从源码构建

使用带 C++23 支持的 MSVC x64、Windows SDK、xmake 3.x 和 PowerShell 7.4 或更新版。首次配置需要下载依赖。克隆 commonlibf4 分支后，在仓库根目录初始化固定版本的子模块。

    git submodule update --init --recursive


运行以下命令。构建脚本只写入本工程，在 Packages 生成带配置和说明的 ZIP。

    pwsh -File ./build.ps1

依赖许可及例外条款见 vendor/commonlibf4 及其 lib/commonlib-shared 目录中的 LICENSE、EXCEPTIONS。构建包附带这些文件。源码见 https://github.com/Luguode-Rogue/TPSAimFix/tree/commonlibf4 。
