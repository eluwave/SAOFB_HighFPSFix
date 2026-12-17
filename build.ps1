[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Ue4ssSource,
    [Parameter(Mandatory)] [string] $Ue4ssDll,
    [Parameter(Mandatory)] [string] $Headers,
    [Parameter(Mandatory)] [string] $Zydis,
    [Parameter(Mandatory)] [string] $PhysX
)

$ErrorActionPreference = 'Stop'
$source = (Resolve-Path -LiteralPath $Ue4ssSource).Path
$loader = (Resolve-Path -LiteralPath $Ue4ssDll).Path

$revision = & git.exe -C $source rev-parse --short=8 HEAD
if ($LASTEXITCODE -ne 0 -or $revision -ne '17e30d5c' -or
    -not (Test-Path -LiteralPath (Join-Path $source 'deps/first/Unreal/include/Unreal/UObject.hpp'))) {
    throw 'Use UE4SS source at 17e30d5c with its Unreal submodule initialized.'
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$visualStudio = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $visualStudio) { throw 'Visual Studio with the MSVC x64 tools is required.' }
$env:Path = "$(Split-Path -Parent $vswhere);$env:Path"
$vcvars = Join-Path $visualStudio 'VC/Auxiliary/Build/vcvars64.bat'
$environment = & cmd.exe /d /c "call `"$vcvars`" >nul && set"
if ($LASTEXITCODE -ne 0) { throw 'Could not initialize the MSVC x64 tools.' }
foreach ($line in $environment) {
    if ($line -match '^([^=]+)=(.*)$') {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}

$build = "$PSScriptRoot/build"
$dlls = "$build/HighFPSFix/dlls"
New-Item -ItemType Directory -Force $dlls | Out-Null
$deps = (Resolve-Path "$Headers").Path
$imgui = "$deps/imgui"
$fmt = "$deps/fmt"
$textEdit = "$deps/textedit"
$exports = & dumpbin.exe /nologo /exports $loader
$symbols = foreach ($line in $exports) {
    if ($line -match '^\s+\d+\s+[\da-fA-F]+\s+[\da-fA-F]+\s+(\?\S+)') { $Matches[1] }
}
if (-not ($symbols -like '??0CppUserModBase@*') -or -not ($symbols -like '?Realloc@FMemory@*')) {
    throw 'Use the matching UE4SS Shipping x64 DLL.'
}
$definition = Join-Path $build 'UE4SS.def'
$importLibrary = Join-Path $build 'UE4SS.lib'
@('LIBRARY UE4SS.dll', 'EXPORTS') + $symbols | Set-Content -LiteralPath $definition -Encoding Ascii
& lib.exe /nologo /machine:x64 "/def:$definition" "/out:$importLibrary"
if ($LASTEXITCODE -ne 0) { throw 'Could not build the UE4SS import library.' }

$includes = @($build, (Join-Path $source 'UE4SS/include'), $imgui, $textEdit, (Join-Path $fmt 'include'))
$includes += 'include/Unreal', 'include/Unreal/Core', 'generated_include' |
    ForEach-Object { Join-Path $source "deps/first/Unreal/$_" }
$includes += Get-ChildItem -LiteralPath (Join-Path $source 'deps/first') -Directory |
    ForEach-Object { Join-Path $_.FullName 'include' } | Where-Object { Test-Path -LiteralPath $_ }
$zydis=(Resolve-Path $Zydis).Path
$includes += "$zydis/include","$zydis/dependencies/zycore/include"
$opts = @('/nologo', '/MD', '/EHsc', '/std:c++latest', '/O2', '/utf-8', '/DUNICODE', '/D_UNICODE',
    '/DUE_BUILD_SHIPPING=1', '/DPLATFORM_WINDOWS', '/DPLATFORM_MICROSOFT', '/DOVERRIDE_PLATFORM_HEADER_NAME=Windows',
    '/DUBT_COMPILED_PLATFORM=Win64', '/DFMT_HEADER_ONLY')
$opts += $includes | ForEach-Object { "/I$_" }

$sdk=(Resolve-Path -LiteralPath $PhysX).Path
$opts += @('/DNDEBUG',"/I$sdk/PhysX_3.4/Include","/I$sdk/PxShared/include")
# Use the game's loaded PhysX runtime. No SDK DLLs are bundled.
& cl.exe @opts /LD "$PSScriptRoot/native/clock.cpp" "/Fo:$build/clock.obj" "/Fe:$dlls/main.dll" /link $importLibrary "/IMPLIB:$build/clock.lib" `
    "/LIBPATH:$sdk/Lib/Win64/VS2015" PhysX3_x64.lib delayimp.lib /DELAYLOAD:PhysX3_x64.dll
if ($LASTEXITCODE) {throw "HighFPSFix build failed"}
