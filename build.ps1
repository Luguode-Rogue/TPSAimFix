# Run from PowerShell 7. Native failures must terminate packaging.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Push-Location $PSScriptRoot
try {
    xmake f -y -p windows -a x64 -m releasedbg --runtimes=MT
    xmake -y -j 8 TPSAimFix
    # Strip only the absolute prefix of the SDK diagnostic string. Preserve
    # the suffix at its original offset for references to the shorter string.
    $dll = Join-Path $PSScriptRoot 'dist/F4SE/Plugins/TPSAimFix.dll'
    $bytes = [IO.File]::ReadAllBytes($dll)
    $prefix = [Text.Encoding]::UTF8.GetBytes("$PSScriptRoot\")
    $header = [Text.Encoding]::Latin1.GetString($prefix) + 'vendor\commonlibf4\include\F4SE/Interfaces.h' + [char]0
    $image = [Text.Encoding]::Latin1.GetString($bytes)
    $pos = $image.IndexOf($header, [StringComparison]::Ordinal)
    if ($pos -ge 0) {
        $label = [Text.Encoding]::ASCII.GetBytes('TPSAimFix/'.PadRight($prefix.Length, '/'))
        if ($label.Length -ne $prefix.Length) { throw 'Invalid diagnostic prefix length' }
        $label.CopyTo($bytes, $pos)
        [IO.File]::WriteAllBytes($dll, $bytes)
    }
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
    $archive = Join-Path $PSScriptRoot 'Packages/TPSAimFix-0.7.3-CommonLibF4-1.10.163.zip'
    Compress-Archive -Path "$stage/*" -DestinationPath $archive -Force
    Get-FileHash $archive
} finally { Pop-Location }
