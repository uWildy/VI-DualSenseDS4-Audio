param([switch]$OverlayOnly)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$src = Join-Path $root 'src'
$build = Join-Path $root 'build'
# lld-link, or the same LLD binary in COFF mode (LLVM-MinGW ships only ld.lld).
$found = Get-Command lld-link -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
if ($found) { $linker = @($found.Source) }
else {
    $found = Get-Command ld.lld -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $found) { throw 'lld-link or ld.lld must be on PATH' }
    $linker = @($found.Source, '-flavor', 'link')
}
function lld-link { & $linker[0] @($linker | Select-Object -Skip 1) @args }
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
        & clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -ffunction-sections -fdata-sections -Wall -Wextra -c "$root\tools\windows\ds4bt_tone.c" -o tone.obj
        if ($LASTEXITCODE) { throw 'Tone tool compile failed' }
        & lld-link /entry:entry /subsystem:console /nodefaultlib /opt:ref "/out:$root\ds4bt-tone.exe" tone.obj kernel.lib hid.lib setup.lib
        if ($LASTEXITCODE) { throw 'Tone tool link failed' }
    }
    & clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -ffunction-sections -fdata-sections -Wall -Wextra -c "$src\overlay.c" -o overlay.obj
    if ($LASTEXITCODE) { throw 'Overlay compile failed' }
    & lld-link /dll /entry:DllMain /nodefaultlib /opt:ref "/out:$root\VI-DualSenseOverlay.asi" /noimplib overlay.obj kernel.lib
    if ($LASTEXITCODE) { throw 'Overlay link failed' }
} finally { Pop-Location }
