# MaxSu Power Attack Direction Control — CommonLibSSE-NG Rebuild

For The Elder Scrolls V: Skyrim Special Edition **1.5.97 (SE)**, **1.6.1170 (AE)**,
and **1.7.104 (AE)**. One DLL works with the matching SKSE64 and Address Library
for SKSE Plugins files for each runtime. VR is not supported by this build.

This repository is a CommonLibSSE-NG rebuild and maintenance update of MaxSu's
*MaxSu Power Attack Direction Control* (current version **0.3.4.0**).

## Runtime compatibility

| Game runtime | SKSE64 | Address Library file | Status |
| --- | --- | --- | --- |
| 1.7.104.0 | 2.3.1 (`skse64_1_7_104.dll`) | `versionlib-1-7-104-0.bin` (format 5) | Tested in game: main menu OK; `loaded correctly (00030030)`; hooks installed; SPA gate installed |
| 1.6.1170.0 | 2.2.8 (`skse64_1_6_1170.dll`) | `versionlib-1-6-1170-0.bin` (format 2) | Tested in game: same as above |
| 1.5.97.0 | 2.0.20 (`skse64_1_5_97.dll`) | `version-1-5-97-0.bin` (format 1) | Tested in game (best-of-both-worlds downgrade with 1.71 masters and BEES 1.3): main menu OK; `loaded correctly (00030030)`; hooks installed; SPA gate installed |

Why one DLL covers all three runtimes:

- `SKSEPluginInfo` uses `RuntimeCompatibility = AddressLibrary` and
  `StructCompatibility = Independent`. `REL::RelocationID` resolves addresses
  through the Address Library database at startup; no per-version function
  addresses are hard-coded.
- Since 1.7.99, the `PlayerInputHandler` vtable has two additional virtual
  slots. The code uses
  `REL::VersionShift(0x4, RE::PlayerInputHandler::kAE1799AddedVFuncCount, SKSE::RUNTIME_SSE_1_7_99)`,
  and CommonLibSSE-NG selects the slot at runtime (`0x4` on 1.5.97/1.6.x,
  `0x6` on 1.7.99+).
- This build uses `ENABLE_SKYRIM_SE=ON`, `ENABLE_SKYRIM_AE=ON`, and
  `ENABLE_SKYRIM_VR=OFF`. The tested addresses (40551, 41557, and the vtable
  VariantIDs) exist in the Address Library databases for 1.5.97, 1.6.1170, and
  1.7.104.
- SKSE64 itself differs between runtimes (2.0.20 / 2.2.8 / 2.3.1). Install the
  SKSE64 build that matches the game; the DLL stays the same.
- A 1.5.97 best-of-both-worlds setup (1.5.97 executable with 1.71 masters)
  additionally needs BEES 1.3, or the game crashes during startup (unrelated to
  this plugin). See the test notes below.

## Features

- Preserves the original behavior: determines power attack direction from
  keyboard/gamepad input and writes the result to the ESP global variable
  `0xD61`.
- Preserves the original TDM (True Directional Movement) compatibility branch.
- **Continuous direction synchronization (since 0.3.4.0)**: a prepended input
  listener keeps the direction global aligned with the held movement input,
  and the attack-button hook remains as a fallback. Right attack, left attack
  and dual attack events are all covered. This prevents left-hand chained power
  attacks from reusing a previous direction when the next attack starts after
  the movement key is released.
- **Left-hand chained power attacks (since 0.3.4.0)**: follow-up left-hand
  power-attack requests that arrive while the previous power attack has not
  finished its action-graph reset are held and replayed after the second
  `attackStop` in the correct order (`attackStartLeftHand`, then the
  power-start event). During the idle window after the first `attackStop`,
  quick follow-up attacks are forwarded immediately; if the engine upgrades
  that attack to a power attack, the power-start event is passed straight
  through and tracking restarts, so the follow-up can chain or interrupt a
  normal attack without duplicating a power attack or falling back to a
  DW/normal animation.
- **Simple Power Attack SKSE compatibility (optional, enabled automatically)**
  - When `SimplePowerAttack.dll` is detected (verified with the 1.0.0.0 build),
    redirects the `TESActionData::Process()` call site inside `PerformAction`.
  - One-handed forward power attacks: blocks duplicate submissions throughout
    the attack state machine (all non-`kNone` states: `kDraw`, `kSwing`, `kHit`,
    `kNextAttack`, `kFollowThrough`). In `kNone`, submission remains blocked
    until the forward attack's **second `attackStop`** (the true behavior graph
    reset) reopens the gate.
  - A single forward press blocked during the reset window (after the first
    `attackStop` and before the second) is buffered once and submitted
    automatically when the reset completes. Rapid presses do not lose the last
    valid input and never restart an unfinished attack.
  - Other directions, two-handed weapons, and setups without Simple Power
    Attack are unaffected by this gate.
  - If `SimplePowerAttack.dll` is detected but its `Process` call site cannot
    be found (for example, after a game or SPA update changes the code shape),
    the plugin writes an `error` to the log and shows an in-game message box
    instead of failing silently.
- **Other one-key power attack mods** (`SKSEPowerAttack.dll`): use the same
  direction-sync input listener; the SPA gate is not enabled.
- One-handed weapon classification is implemented in a single place;
  diagnostics log at `info` level by default, with detailed gate/animation
  events at `debug` level.
- Logs flush once per second (since 0.3.3.0), so `info` logs can be read without
  waiting for a normal game exit.

## Package contents

This package does **not** include `Maxsu_PowerAttackControl.esp` or
`MaxsuPowerAttackControl.ini`. Install those original data files from
[Better Power Attack Direction Control - SSE](https://www.nexusmods.com/skyrimspecialedition/mods/49648).
This package contains only the rebuilt DLL, documentation, and license files:

```
SKSE/Plugins/MaxsuPowerAttackControl.dll     (CommonLibSSE-NG rebuild, 0.3.4.0)
README.md
LICENSE                                       (full GNU GPL v3.0 text)
THIRD_PARTY_NOTICES.md
LICENSES/MIT.txt                              (MIT license for the original MaxSu source)
LICENSES/CommonLibSSE-NG/
    COPYING.txt
    EXCEPTIONS.md
    LICENSE-MIT.txt
    LICENSE-hde64.txt
    README.md
SHA256SUMS.txt
```

> The original mod's `Maxsu_PowerAttackControl.esp` and
> `SKSE/Plugins/MaxsuPowerAttackControl.ini` must be kept. **Do not rename the
> ESP file**, or the plugin will not find the `0xD61` global variable inside
> it. The original `SKSEPowerAttack.dll` compatibility behavior and
> configuration remain as described by the original mod.

## Installation

1. Install [SKSE64](https://skse.silverlock.org/) and
   [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
   matching your game version (see the table above).
2. Install the original mod
   [Better Power Attack Direction Control - SSE](https://www.nexusmods.com/skyrimspecialedition/mods/49648)
   in MO2 and keep it enabled in the load order.
3. Install this package as a separate mod after the original mod so that it
   overwrites only `SKSE/Plugins/MaxsuPowerAttackControl.dll`; alternatively,
   copy this package's `SKSE/Plugins/MaxsuPowerAttackControl.dll` over the same
   path in the original mod.
4. Optionally install
   [Simple Power Attack SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/175093)
   (and its prerequisite
   [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352))
   for one-key power attacks. Before launching, confirm both
   `SimplePowerAttack.dll` and `MaxsuPowerAttackControl.dll` are enabled.
5. Load this mod after mods that alter similar power attack behavior.

## Configuration (same as the original)

The configuration file comes from the original mod:
`SKSE/Plugins/MaxsuPowerAttackControl.ini` (not included in this package).

- `[Main] EnableDebugMessage = 0` — set to `1` to enable debug log output
  (`[calib]`, `[anim]`, `[spa-gate]`, `[spa-buffer]`, etc.).
- `[GamePad] LeftStickThreshold = 0.25` — left-stick direction threshold for
  gamepad input; valid range is `0 < value < 1`.

## Logs

Path: `Documents\My Games\Skyrim Special Edition\SKSE\MaxSuPowerAttackControl.log`

On a normal load, look for:

- `MaxSuPowerAttackControl v0.3.4.0`
- `MaxSuPowerAttackControl loaded`
- `Hook Power Attack Control!`
- `[spa-gate] installed: SPA version=..., ...` (when Simple Power Attack is also loaded)

If you see `[spa-gate] ... failed` or the in-game message
"SimplePowerAttack hook could not be installed", the current SPA build is not
supported and the forward power attack fix is not active.

## Multi-runtime test notes

1. SKSE: 1.6.1170 used SKSE64 2.2.8; 1.7.104 used SKSE64 2.3.1 (at the time,
   Nexus downloads were blocked by Cloudflare and GitHub had source only, so
   `skse64_1_7_104.dll`, `skse64_loader.exe`, and `skse64_steam_loader.dll`
   were built locally from the official `v2.3.1` source with the common
   library under MSVC 2022); 1.5.97 used the official SKSE64 2.0.20.
2. A 1.5.97 best-of-both-worlds downgrade (keeping the 1.7.99/1.7.104 masters,
   whose HEDR is 1.71) also requires BEES (Backported Extended ESL Support) 1.3.
   Without BEES, the game crashes after `kInputLoaded` and before `kDataLoaded`
   (in InitTESThread, `SkyrimSE.exe+05E1F22` reads `[rax+0x158]` with `rax=0`;
   disabling all Creation Club content, `Skyrim.ccc`, or keeping only base ESPs
   did not help; the crash is unrelated to this plugin). With BEES installed,
   the main menu loads normally. Since Nexus was unreachable at the time,
   `BackportedESLSupport.dll` (895,488 bytes, SHA-256
   `DD0BCFB7A86032648221F101928158222CE4D4D794D761CEAC5BD9F5CB0CA5ED`) was
   built locally from Nukem9's `skyrimse-backported-esl-support` source (1.3)
   with CommonLibSSE-NG 6.6.3. The SKSE log showed
   `BackportedESLSupport 01030000 loaded correctly`, and its log listed the
   masters emulated with old headers.
3. Game files were backed up before testing (`SkyrimSE.exe`,
   `SkyrimSELauncher.exe`, `Data\Skyrim - Shaders.bsa`, and the four SKSE root
   files); SHA-256 hashes were checked before each test.
4. Minimal test environment (no large mod-list load order): `Data\` contained
   only `Maxsu_PowerAttackControl.esp`, the DLL, INI, `SimplePowerAttack.dll`
   (1.0.0.0), and the runtime's Address Library file under `SKSE\Plugins\`;
   `Plugins.txt` enabled only `Skyrim.esm`, `Update.esm`, and
   `Maxsu_PowerAttackControl.esp`; `Data\Scripts` reused the existing SKSE
   scripts; BEES 1.3 and CrashLogger 1.29.3 were added for the 1.5.97 test.
5. Each runtime's `skse64_loader.exe` was launched with the game directory as
   the working directory, and the main menu was confirmed by screenshot.
6. Both logs were checked: the SKSE log should show
   `SKSE64 runtime: initialize (version = 2.3.1 / 2.2.8 / 2.0.20 ...)` and
   `plugin MaxsuPowerAttackControl.dll (... 00030040) loaded correctly`; this
   plugin's log should show `Data Load CallBack Trigger!`,
   `Hook Power Attack Control!`, and `[spa-gate] ... installed`. Field logs for
   1.5.97 are stored separately in `.runtime-test\logs-1.5.97-test\`.
7. After each test, the game was closed and all changed files were restored
   (game executable, SKSE files, `Plugins.txt`, logs, `Data\SKSE`, etc.). All
   three runtimes were restored to their pre-test states.

0.3.4.0 result (2026-12-17): the same minimal test bench was run on all three
runtimes with this DLL (`MaxsuPowerAttackControl 00030040`), Simple Power
Attack 1.0.0.0 and each runtime's Address Library file.

- 1.5.97: SKSE64 2.0.20 (`01050610`) + BEES 1.3; messages 0/1/6/8; no crash.
  Plugin log: `v0.3.4.0` -> direction-sync sink -> `NotifyAnimationGraph` hook
  installed -> SPA gate installed (`real Process=0x7FF76E7A6120`, i.e. offset
  `0x6E6120` = Address Library ID 40551) -> `build active`.
- 1.6.1170: SKSE64 2.2.8 (`01064920`); messages 0/1/6/8; no crash. Plugin log:
  `v0.3.4.0` -> direction-sync sink -> `NotifyAnimationGraph` hook installed ->
  SPA gate installed (`real Process=0x7FF76FC7AD30`, i.e. offset `0x77AD30` =
  ID 41557) -> `build active`.
- 1.7.104: SKSE64 2.3.1 (`01070680`); messages 0/1/6/8; no crash. Plugin log:
  `v0.3.4.0` -> direction-sync sink -> `NotifyAnimationGraph` hook installed ->
  SPA gate installed (`real Process=0x7FF78F0FDB80`, i.e. offset `0x78DB80` =
  ID 41557) -> `build active`.

This run verifies loading, the behavior-graph hook and the SPA gate on all
three runtimes at the main-menu level (kDataLoaded); in-game combat behavior
was verified on 1.6.1170. Field logs: `.runtime-test\logs-0.3.4.0-1.5.97`,
`.runtime-test\logs-0.3.4.0-1.6.1170`, `.runtime-test\logs-0.3.4.0-1.7.104`.

1.5.97 result (2026-12-15): SKSE64 2.0.20 + BEES 1.3 +
`version-1-5-97-0.bin` + this DLL 0.3.3.0 + SimplePowerAttack 1.0.0.0 reached
the main menu. `skse64.log` contained messages 0/1/6/8 and
`MaxsuPowerAttackControl.dll (00000001 MaxSuPowerAttackControl 00030030) loaded correctly`.
The plugin log showed: v0.3.3.0 -> loaded -> Register Event Call Back ->
`[spa-gate] kInputLoaded` -> `Data Load CallBack Trigger!` ->
`Hook Power Attack Control!` ->
`Detected SimplePowerAttack.dll ... installing SPA Process gate` ->
`[spa-gate] installed: SPA version=1.0.0.0, base=0x7FFAB98B0000, real Process=0x7FF764496120`
-> `[spa-gate] build active`. The offset
`0x7FF764496120 - 0x7FF763DB0000 = 0x6E6120` matches Address Library ID 40551
for 1.5.97.

## Building

Dependencies:

- Visual Studio 2022 Build Tools (MSVC, C++23)
- CMake 3.21+ and Ninja
- vcpkg (`x64-windows-static`, with spdlog, fmt, and DirectXTK)
- A local CommonLibSSE-NG source tree, including its static library (default
  path `C:/ftlib/CommonLibSSE-NG`)

```bat
:: Adjust the VC / SDK / vcpkg / CommonLibSSE-NG paths in build.bat for your machine, then:
build.bat
```

Or use CMake directly (VR off, SE and AE targets on; the same build serves
1.5.97, 1.6.1170, and 1.7.104):

```bat
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
  -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF ^
  -DCOMMONLIBSSE_NG_DIR=<CommonLibSSE-NG path>
cmake --build build
```

Output: `build\MaxsuPowerAttackControl.dll`.

## Tests

`ForwardAttackGate` is a pure C++ state machine (`include/ForwardAttackGate.h`);
its unit tests are in `tests/GateStateTests.cpp` and do not depend on RE or SKSE:

```bat
ctest --test-dir build --output-on-failure
```

Alternatively, compile and run directly:

```bat
cl /nologo /EHsc /std:c++latest /utf-8 /O2 /DNDEBUG /I include tests\GateStateTests.cpp /Fe:build\gate_state_tests.exe /Fo:build\gate_state_tests.obj
build\gate_state_tests.exe
```

## Changes

### 0.3.4.0 — 2026-12-17

- Fixed left-hand weapon chained power attacks reusing the previous direction
  when a neutral power attack was pressed quickly after a left/right/back power
  attack. The direction global now follows held movement input continuously
  through a prepended input listener, and dual attack events are covered.
- Left-hand power attack chains are now gated until the action graph resets
  (second `attackStop`) and replayed in the right order (`attackStartLeftHand`
  then the power-start event), preventing stale-direction swings, duplicate
  power attacks and DW/normal fallback animations.
- Quick follow-up left-hand attacks are forwarded immediately in the
  post-`attackStop` idle window so they chain and interrupt normal attacks
  without losing the direction fix.
- Hardened key-state and input-manager lookups against null pointers.

## Credits

Thanks to the original authors and the authors of prerequisite mods (all links
are clickable):

- [MaxSu (Maxsu)](https://www.nexusmods.com/skyrimspecialedition/mods/49648) —
  original mod
  [Better Power Attack Direction Control - SSE](https://www.nexusmods.com/skyrimspecialedition/mods/49648)
  and its [source code](https://github.com/max-su-2019/MaxSuPowerAttackControl-SSE).
- [Bottle](https://www.nexusmods.com/skyrimspecialedition/mods/175093) and
  [jarari](https://www.nexusmods.com/profile/jarari) — author and contributor
  of [Simple Power Attack SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/175093)
  ([source code](https://github.com/InTheBottle/Simple-Power-Attack)). This
  plugin interacts with it at runtime only and does not redistribute its files.
- [meh321](https://www.nexusmods.com/skyrimspecialedition/mods/32444) —
  [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444).
- The SKSE team — [Skyrim Script Extender (SKSE64)](https://skse.silverlock.org/).
- [Ryan-rsm-McKenzie](https://github.com/Ryan-rsm-McKenzie/CommonLibSSE) and
  [alandtse and the CommonLibSSE-NG contributors](https://github.com/alandtse/CommonLibSSE-NG) —
  CommonLibSSE / CommonLibSSE-NG.
- [Nukem9](https://github.com/Nukem9/skyrimse-backported-esl-support) —
  Backported Extended ESL Support (referenced only for the 1.5.97 test
  environment).
- Bethesda Game Studios — The Elder Scrolls V: Skyrim Special Edition.

## License

- The rebuild and maintenance code in this project is licensed under the
  **GNU General Public License, version 3 or later (GPL-3.0-or-later)**. The
  full terms are in [`LICENSE`](LICENSE).
- The original MaxSu Power Attack Direction Control source is licensed under
  the **MIT License**, Copyright (c) 2019 Ryan-rsm-McKenzie; the original terms
  are in [`LICENSES/MIT.txt`](LICENSES/MIT.txt).
- CommonLibSSE-NG is licensed under **GPL-3.0-or-later with the Modding
  Exception and the GPL-3.0 Linking Exception**; see
  [`LICENSES/CommonLibSSE-NG/`](LICENSES/CommonLibSSE-NG/).
- This release does not include the ESP, INI, or any data files from the
  original mod. Simple Power Attack is not redistributed; it is supported only
  through a runtime compatibility layer.

See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for full third-party
component and link notices. Source repository:
<https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG>.

## AI disclosure

The code changes, tests, and documentation were produced with generative AI
assistance. The original MaxSu code is human-authored. Verified on 1.5.97,
1.6.1170 and 1.7.104.
