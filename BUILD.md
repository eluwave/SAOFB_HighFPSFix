# Build

Use Windows x64, Visual Studio 2022 with the C++ desktop workload, PowerShell and Git. Check out RE-UE4SS at commit `17e30d5c` with its Unreal submodule and generated headers. Supply the matching Shipping x64 UE4SS.dll.

The headers directory should contain `imgui/`, `textedit/` and `fmt/include/` from the UE4SS build dependencies. The Zydis directory should contain `include/` and `dependencies/zycore/include/`. Use the same dependency revisions as your UE4SS build.

Run from the repository root, replacing the example paths with your own.

```powershell
./build.ps1 -Ue4ssSource C:/src/RE-UE4SS -Ue4ssDll C:/game/ue4ss/UE4SS.dll -Headers C:/src/headers -Zydis C:/src/zydis
python package.py
```

The archive is written to `build/`. The game and UE4SS are not bundled. The native code targets the Windows 1.9.0 executable. Check its function signatures and object layouts before porting it.

## Tests

Use Python 3.9 or later with lupa installed. Run the native test commands in an x64 Visual Studio developer shell after building.

```powershell
python tests/player.py
python tests/enemy.py
cl /nologo /EHsc /std:c++20 /Fo:build/test.obj /Fe:build/test.exe /Inative tests/native.cpp
./build/test.exe
```

The tests simulate timing and object lifecycles. Verify the native callbacks in game after each change.
