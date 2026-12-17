# High FPS Fix

## 2.0 beta 7

- **Firing speed** - Corrected shot and burst timing for more handguns, rifles, shotguns and launchers, including Long Stroke, HGBST3 Kamui, MEBR Special, Dragon Killer, Al-Nassr, Valkyrie and GL6 Mjolnir.
- **Dual wielding** - Adjusted timing separately for supported weapon pairs, including Honeycomb 87, Impact Wind, Peacock, Lupus, Crimson Roar and Holy Arrow. Dual wielding retains its intended fire rate advantage.
- **Accuracy** - Fixed recoil recovering too quickly at high FPS for player firearms, including dual-wielded weapons, and compatible enemy and NPC weapons. Also corrected how quickly the player's bullet circle tightens while aiming.
- **Co-op** - Corrected S-Type Light Facsimile firing speed, aim and bullet timing in Special Challenge γ. Improved support for multiple pistol Facsimiles firing at once.
- **Hair physics** - Fixed hair lifting away from the head at high FPS on female hairstyles 1, 4, 7, 9 and 38. Hair collisions stay enabled. The fix reapplies after spawning or changing outfits.
- **Dungeon cameras** - Fixed the camera moving too fast and passing through doors during supported unlock sequences. Story cinematics and dialogue scenes are unchanged.
- **Cleanup** - Reduced background checks and removed test hotkeys and diagnostic recording. Menu timing and red targeting lines retain their original behavior.

## 2.0 beta 6

**High FPS Weapon Swap Fix** is now **High FPS Fix**. This update expands the original swap fix to cover more gameplay affected by frame rate.

- **Weapon swapping** - Tap to swap and hold to disarm, even at 240 FPS.
- **Firing speed** - Adjusted the delay between shots for supported sniper rifles and shotguns, including Calm Hound, Force 2, AMR Grim Reaper, Honeycomb 87 and Impact Wind.
- **Scope sway** - Corrected the automatic movement of magnified scopes at high FPS. Mouse and controller sensitivity stay unchanged.
- **Enemy and NPC aim** - Reduced excessive tracking across 57 enemy actions and adjusted how often human NPCs update their aim.
- **Facsimiles** - Corrected grounded pistol firing and aim timing for S-Type Light. Adjusted projectile timing for S-Type Breaker to make close-range shots easier to dodge at high FPS.
- **AI projectiles** - Applied 30 Hz movement and first-update timing to compatible enemy and NPC bullets. Wider loadout support is experimental. Player projectiles are unchanged.
- **Missiles** - Corrected acceleration for Shooting Phage and Launcher Laelaps.
- **Boss behavior** - Adjusted attack decisions, follow-ups and recovery timing for Angry Berserker and Bloody Butcher.
- **Performance and installation** - Spread asset checks across frames to reduce hitches after area changes. All fixes now run in one native UE4SS DLL and adjust automatically without hotkeys or FPS presets.

### Upgrading

Remove the old weapon swap .pak and matching .sig or disable the old WeaponSwapFPSFix mod before installing. If you used a test build, move HighFPSFix, EnemyTiming and DecisionReader out of the Mods folder first. See the [installation guide](INSTALL.md) for requirements and compatibility.

### Changes since the first 2.0 beta

- Replaced the separate Lua and native mods with one HighFPSFix folder. No Scripts folder is required.
- Added checks for enemy aiming data that loads in stages or resets during area changes.
- Reduced repeated lookups for unloaded assets and spread action checks across frames.
- Replaced beta 5's sensitivity adjustment with a correction for automatic scope sway.
