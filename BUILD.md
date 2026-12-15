# Build

Use Windows x64, Visual Studio 2022 with the C++ desktop workload, PowerShell, Python 3.9 or later and Git. Check out RE-UE4SS at commit `17e30d5c` with its Unreal submodule and generated headers. Supply the matching Shipping x64 UE4SS.dll.

The headers directory should contain `imgui/`, `textedit/` and `fmt/include/` from the UE4SS build dependencies. The Zydis directory should contain `include/` and `dependencies/zycore/include/`. Use the same dependency revisions as your UE4SS build.

Run from the repository root, replacing the example paths with your own.

```powershell
./build.ps1 -Ue4ssSource C:/src/RE-UE4SS -Ue4ssDll C:/game/ue4ss/UE4SS.dll -Headers C:/src/headers -Zydis C:/src/zydis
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
