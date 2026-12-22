# Caesar

Open source cheat for Steam version of **Counter-Strike 1.6**. It is an enhanced version of [NorAdrenaline](https://github.com/hackovh/NorAdrenaline).

### Key changes from NorAdrenaline

* new JSON-based configuration system, which greatly improved config loading/saving performance
* [MinHook](https://github.com/TsudaKageyu/minhook) for the GCC build
* many old C-style items replaced with C++ ones
* slightly improved cheat loading time

### Changes in this fork

* rage aimbot and anti-aim were removed completely; only the legit aimbot (per-weapon settings) remains
* new **RCS** (recoil control system): compensates the punch angle while firing
  (`strength`, `speed`, `only_while_firing` in the `rcs` config section)
* **triggerbot**: fires along the real bullet direction (view + punch * 2, optional spread),
  checks occlusion with a player trace (so it does not shoot through walls/teammates)
  and has a configurable reaction delay (`trigger_delay`, slider "Delay")
* **sound-based player tracker**: remembers the last position every player was heard at
  and draws it when the server hides the entity (WH blockers such as whblocker / UAC);
  `esp_sound_track`, `esp_history_time`
* aimbot angle writes are throttled so server-side anti-cheats that flag per-frame
  angle changes (e.g. UltimateAntiCheat "Shake") do not accumulate detections
  (`uac_safe_angles`)
* aimbot FOV circle (`draw_aim_fov`) follows the legit aimbot's current FOV

## Build with xmake

Requires Windows, xmake, and a **32-bit MinGW-w64 GCC toolchain** (i686).
Visual Studio is not required. A 64-bit-only GCC distribution cannot build
this project: the game interfaces and assembly are 32-bit.
MinHook 1.3.4 sources and license are bundled in `third_party/minhook-1.3.4`;
the build does not use the old MSVC `Caesar/detours.lib`.

Run from the repository directory:

```powershell
xmake f -p mingw -a i386 -m release --mingw="C:\path\to\mingw32"
xmake
```

Replace the toolchain path with your MinGW directory containing `bin/g++.exe`.
If the correct 32-bit toolchain is already detected, omit `--mingw`.
Output: `build/mingw/i386/release/Caesar.dll`.

For a debug build:

```powershell
xmake f -p mingw -a i386 -m debug --mingw="C:\path\to\mingw32"
xmake
```

Output: `build/mingw/i386/debug/Caesar.dll`.
The original Visual Studio files are retained as legacy project files;
the maintained build is `xmake.lua`.

## License

Copyright (c) 2018 Daniel Krupiński

Caesar is licensed under [MIT License](LICENSE).
