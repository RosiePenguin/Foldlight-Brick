param(
    [ValidateSet('Windows','Brick')][string]$Target = 'Windows',
    [string]$Zig = 'zig',
    [string]$Compiler = 'g++'
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
New-Item -ItemType Directory -Path local,dist -Force | Out-Null
function Get-VerifiedFile([string]$Uri, [string]$Path, [string]$Hash) {
    if (!(Test-Path -LiteralPath $Path) -or (Get-FileHash -LiteralPath $Path).Hash -ne $Hash) {
        Invoke-WebRequest -Uri $Uri -OutFile $Path -UseBasicParsing
    }
    if ((Get-FileHash -LiteralPath $Path).Hash -ne $Hash) { throw "Invalid download $Path" }
}
function Assert-Success {
    if ($LASTEXITCODE -ne 0) { throw "Build failed with exit code $LASTEXITCODE" }
}

Get-VerifiedFile 'https://www.libsdl.org/release/SDL2-devel-2.30.11-mingw.tar.gz' 'local/sdl-win.tar.gz' '0590db0a47b564aab92499ed03eaa75db9aee17c371080caa3b05df9d49d9ff9'
$sdl = 'local/SDL2-2.30.11/x86_64-w64-mingw32'
if (!(Test-Path "$sdl/include/SDL2/SDL.h")) {
    tar.exe -xzf local/sdl-win.tar.gz -C local
    Assert-Success
}
$sources = (Get-ChildItem -Path 'src/*.cpp').FullName
if ($Target -eq 'Windows') {
    $app = 'dist/Windows/Foldlight'
    New-Item -ItemType Directory -Path $app -Force | Out-Null
    & $Compiler -std=c++17 -O2 "-I$sdl/include/SDL2" $sources "-L$sdl/lib" -lSDL2 -static-libstdc++ -static-libgcc -o "$app/Foldlight.exe"
    Assert-Success
    Copy-Item -LiteralPath "$sdl/bin/SDL2.dll" -Destination $app -Force
    Copy-Item -LiteralPath 'local/SDL2-2.30.11/LICENSE.txt' -Destination "$app/SDL2-LICENSE.txt" -Force
} else {
    Get-VerifiedFile 'https://deb.debian.org/debian/pool/main/libs/libsdl2/libsdl2-2.0-0_2.0.14+dfsg2-3+deb11u1_arm64.deb' 'local/arm.deb' '8a8b0ef43a4d7825a23ea817e7dd656dde7fe3fe58e87d20c7fdfd4fc72f373c'
    $linkLib = 'local/arm/usr/lib/aarch64-linux-gnu/libSDL2-2.0.so.0.14.0'
    if (!(Test-Path -LiteralPath $linkLib)) {
        wsl.exe -- dpkg-deb -x local/arm.deb local/arm
        Assert-Success
    }
    $app = 'dist/Brick/Apps/Foldlight'
    New-Item -ItemType Directory -Path $app -Force | Out-Null
    & $Zig c++ -target aarch64-linux-gnu.2.17 -std=c++17 -O2 -s "-I$sdl/include/SDL2" $sources $linkLib '-Wl,--allow-shlib-undefined' -o "$app/foldlight"
    Assert-Success
    Copy-Item -Path 'platform/brick/*' -Destination $app -Force
}
Copy-Item -LiteralPath levels,assets -Destination $app -Recurse -Force
Copy-Item -LiteralPath LICENSE -Destination $app -Force
Write-Host "Ready in $app"
