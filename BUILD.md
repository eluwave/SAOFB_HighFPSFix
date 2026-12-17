# Build

Use Windows x64, Visual Studio 2022 with the C++ desktop workload, PowerShell, Python 3.9 or later and Git. Check out RE-UE4SS at commit `17e30d5c` with its Unreal submodule and generated headers. Supply the matching Shipping x64 UE4SS.dll.

The headers directory should contain `imgui/`, `textedit/` and `fmt/include/` from the UE4SS build dependencies. The Zydis directory should contain `include/` and `dependencies/zycore/include/`. Use the same dependency revisions as your UE4SS build.

Use the PhysX 3.4 SDK headers and Win64 VS2015 import libraries from Unreal Engine 4.27. The mod uses the existing PhysX runtime shipped with the game.

Run from the repository root, replacing the example paths with your own.

```powershell
./build.ps1 -Ue4ssSource C:/src/RE-UE4SS -Ue4ssDll C:/game/ue4ss/UE4SS.dll -Headers C:/src/headers -Zydis C:/src/zydis -PhysX C:/UE_4.27/Engine/Source/ThirdParty/PhysX3
python package.py
```

The ZIP in `build/` contains one native DLL and the empty UE4SS activation marker. Python is only used for packaging. The game and UE4SS are distributed separately. Check the executable version, signatures and object layouts before porting to another build.

## Tests

Run in an x64 Visual Studio developer shell after building.

```powershell
cl /nologo /EHsc /std:c++20 /Fo:build/test.obj /Fe:build/test.exe /Inative tests/native.cpp
./build/test.exe
cl /nologo /EHsc /std:c++20 /Fo:build/assets.obj /Fe:build/assets.exe /Inative tests/assets.cpp
./build/assets.exe
```

The tests simulate timing and asset lifecycles. Verify the UE4SS callbacks and reflected properties in game after each change.

Run the hair tests with the game PhysX runtime in a separate process. Set the SDK and game paths for your installation.

```powershell
$sdk = 'C:/UE_4.27/Engine/Source/ThirdParty/PhysX3'
cl /nologo /EHsc /MD /O2 /std:c++20 /DNDEBUG /Inative "/I$sdk/PhysX_3.4/Include" "/I$sdk/PxShared/include" /Fo:build/hairtest.obj /Fe:build/hairtest.exe tests/hair.cpp /link "/LIBPATH:$sdk/Lib/Win64/VS2015" PhysX3_x64.lib PhysX3Common_x64.lib PxFoundation_x64.lib PhysX3Extensions_x64.lib delayimp.lib /DELAYLOAD:PhysX3_x64.dll /DELAYLOAD:PxFoundation_x64.dll
./build/hairtest.exe 'C:/game/Engine/Binaries/ThirdParty/PhysX/Win64/VS2015/PhysX3_x64.dll'
```
