# High FPS Fix 2.0 beta 1

For the Windows 1.9.0 version of Sword Art Online: Fatal Bullet. Requires a compatible x64 UE4SS installation with EngineTick and frame callbacks enabled. The native module was built against UE4SS 3.0.1 Beta, commit 17e30d5c. UE4SS is distributed separately.

## Install or update

1. Close the game. Remove the old weapon swap .pak and its matching .sig from SAOFB/Content/Paks or ~mods or disable WeaponSwapFPSFix. Move previous copies of HighFPSFix, EnemyTiming and DecisionReader outside the Mods folder. Remove the earlier HighFPSCadence, CalmHoundTiming and HoneycombTiming test mods if present.
2. Extract the three folders from the ZIP into `SAOFB/Binaries/Win64/ue4ss/Mods/`. Keep the folder names unchanged. Each folder should contain an enabled.txt file.
3. Start the game. Look for `[HighFPSFix]` in UE4SS.log. Weapon timing and AI timing load automatically. The log identifies compatible AI characters as their projectile timing activates.

To uninstall, close the game and remove HighFPSFix, EnemyTiming and DecisionReader. Avoid hot reloading the native module. The mod only changes game state in memory.

## Compatibility

- The swap hold threshold is about one third of a second through 180 FPS and about a quarter second at 240 FPS. The game remembers 60 frames of input.
- Other mods that replace the same input or action data can change the results. Check for bundled copies of ImprovedShooting when comparing firing rates.
- The player firing fix covers specific actions. It does not normalize every weapon or all automatic fire.
- The S-Type Breaker timing was tested at 30, 60, 120 and 240 FPS. Other AI loadouts and groups need more testing. The projectile fix requires a compatible AI-controlled weapon. It skips player-controlled characters, launchers and custom projectile classes. The two missile fixes are separate.
- The extra pistol timing and boss decision corrections each track one eligible AI at a time. General AI projectile timing supports multiple actors. The mod does not add missing simulation frames below 30 FPS.
