param([switch]$OverlayOnly)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$src = Join-Path $root 'src'
$build = Join-Path $root 'build'
New-Item -ItemType Directory -Force $build | Out-Null
Push-Location $build
try {
    $names = if ($OverlayOnly) { @('kernel') } else { @('kernel','ole','hid','setup','avrt') }
    foreach ($name in $names) {
        & lld-link /lib "/def:$src\$name.def" /machine:x64 "/out:$name.lib"
        if ($LASTEXITCODE) { throw "Import library failed: $name" }
    }
    if (-not $OverlayOnly) {
        & clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -ffunction-sections -fdata-sections -Wall -Wextra -c "$src\dualsense_probe.c" -o probe.obj
        if ($LASTEXITCODE) { throw 'Compile failed' }
        & clang --target=x86_64-pc-windows-msvc -c "$src\selector.s" -o selector.obj
        if ($LASTEXITCODE) { throw 'Assembly failed' }
        & lld-link /dll /entry:DllMain /nodefaultlib /opt:ref "/out:$root\VI-DualSenseAudio.dll" /noimplib probe.obj selector.obj kernel.lib ole.lib hid.lib setup.lib avrt.lib
        if ($LASTEXITCODE) { throw 'DLL link failed' }
    }
    & clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -ffunction-sections -fdata-sections -Wall -Wextra -c "$src\overlay.c" -o overlay.obj
    if ($LASTEXITCODE) { throw 'Overlay compile failed' }
    & lld-link /dll /entry:DllMain /nodefaultlib /opt:ref "/out:$root\VI-DualSenseOverlay.asi" /noimplib overlay.obj kernel.lib
    if ($LASTEXITCODE) { throw 'Overlay link failed' }
} finally { Pop-Location }
