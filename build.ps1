# Run from PowerShell 7. Native failures must terminate packaging.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Push-Location $PSScriptRoot
try {
    xmake f -y -p windows -a x64 -m releasedbg --runtimes=MT
    xmake -y -j 8 TPSAimFix
    $stage = Join-Path $PSScriptRoot 'build/package'
    $plugins = Join-Path $stage 'F4SE/Plugins'
    $docs = Join-Path $stage 'Docs/TPSAimFix'
    New-Item -ItemType Directory -Force -Path $plugins,$docs,'Packages' | Out-Null
    Copy-Item 'dist/F4SE/Plugins/TPSAimFix.dll' $plugins
    Copy-Item 'vendor/commonlibf4/LICENSE','vendor/commonlibf4/EXCEPTIONS' $docs
    Copy-Item 'README.md' $docs
    Copy-Item 'vendor/commonlibf4/lib/commonlib-shared/LICENSE' "$docs/CommonLib-Shared-LICENSE"
    Copy-Item 'vendor/commonlibf4/lib/commonlib-shared/EXCEPTIONS' "$docs/CommonLib-Shared-EXCEPTIONS"
    Copy-Item 'F4SE/Plugins/TPSAimFix.ini' $plugins
    Copy-Item 'MCM' $stage -Recurse -Force
    Copy-Item 'README.zh-CN.md' $docs
    $archive = Join-Path $PSScriptRoot 'Packages/TPSAimFix-0.7.2-CommonLibF4-1.10.163.zip'
    Compress-Archive -Path "$stage/*" -DestinationPath $archive -Force
    Get-FileHash $archive
} finally { Pop-Location }
