# High FPS Fix 2.0 beta 7

For the Windows 1.9.0 version of Sword Art Online: Fatal Bullet. Requires a compatible x64 UE4SS installation with EngineTick and StaticConstructObject hooks enabled. The native module was built against UE4SS 3.0.1 Beta, commit 17e30d5c. UE4SS is distributed separately.

## Install or update

1. Close the game. Remove the old weapon swap `.pak` and its matching `.sig` from `SAOFB/Content/Paks/` or `~mods/`. If you used the UE4SS version, disable `WeaponSwapFPSFix`.
2. If you used a test build, move the old `HighFPSFix`, `EnemyTiming` and `DecisionReader` folders out of `Mods/`. Disable `HairPX`, `HairProbe`, `HighFPSCadence`, `CalmHoundTiming` and `HoneycombTiming` if present.
3. Extract the `HighFPSFix` folder from the Nexus ZIP into `SAOFB/Binaries/Win64/ue4ss/Mods/`. It contains `dlls/main.dll` and an empty `enabled.txt`.
4. Start the game. Check `UE4SS.log` for `[HighFPSFix] 2.0-beta.7 native timing initialized`.

To uninstall, close the game and remove the `HighFPSFix` folder. Avoid hot reloading the native module. The mod only changes game state in memory.

## Compatibility

- Automatic scope sway uses a 30 FPS reference. Mouse and gamepad sensitivity stay unchanged. This fix requires UE4SS object hash tables and the stock sway coefficient.
- The swap hold threshold is about one third of a second through 180 FPS and about a quarter second at 240 FPS. The game remembers 60 frames of input.
- Other mods that replace the same input or action data can change the results. Check for bundled copies of ImprovedShooting when comparing firing rates.
- The player firing fix covers specific actions. It does not normalize every weapon or all automatic fire.
- The S-Type Breaker timing was tested at 30, 60, 120 and 240 FPS. Other AI loadouts and groups need more testing. The projectile fix requires a compatible AI-controlled weapon. It skips player-controlled characters, launchers and custom projectile classes. The two missile fixes are separate.
- The pistol timing correction tracks up to 16 eligible Facsimiles. Boss decision timing tracks one eligible boss at a time. General AI projectile timing supports multiple actors. The mod does not add missing simulation frames below 30 FPS.
- Dungeon door cameras require UE4SS object hash tables and the game's standard door camera movement Blueprint.
- Hair correction uses the PhysX runtime shipped with the game. It targets five female hairstyles and leaves outfit physics unchanged.
