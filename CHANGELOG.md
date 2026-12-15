# High FPS Fix

## 2.0 beta 1

Renamed **High FPS Weapon Swap Fix** to **High FPS Fix**.

- Weapon swapping adapts to your frame rate. A quick tap swaps weapons and holding the button disarms you. The fix respects the game's 60-frame input history and recognizes the WeaponsPack timing variant.
- Adjusted the delay between shots for supported sniper rifles and shotguns, including Calm Hound, Force 2, AMR Grim Reaper, Honeycomb 87 and Impact Wind.
- Reduced excessive aim tracking at high FPS across 57 enemy actions. Adjusted how often human NPCs update their aim.
- Corrected missile acceleration for Shooting Phage and Launcher Laelaps.
- Adjusted attack decisions, follow-ups and recovery timing for Angry Berserker and Bloody Butcher.
- Corrected grounded pistol firing intervals and aim timing for the S-Type Light Facsimile.
- Gave each supported AI projectile its own 30 Hz update schedule. This gives you time to dodge the S-Type Breaker Facsimile at close range. The same timing now applies to compatible enemy and NPC handguns, assault rifles, SMGs, sniper rifles, shotguns and Gatling guns. This wider coverage is experimental.
- Combined the fixes in one download. Timing adjusts automatically without hotkeys or a fixed FPS preset.

The player keeps the game's normal projectile simulation. Hair physics, lip sync, UI animations and cutscenes are outside this update.
