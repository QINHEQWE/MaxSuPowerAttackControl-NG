# Nexus Mods page copy — MaxSu Power Attack Direction Control NG

Ready-to-paste copy for Nexus Mods (version 0.3.3.0). This file is kept in the
source repository and is **not** part of the downloadable mod archive.

## Page fields

- **Game:** Skyrim Special Edition
- **Title:** MaxSu Power Attack Direction Control NG (SE/AE 1.5.97–1.7.104)
- **Version:** 0.3.3.0
- **Category suggestion:** Gameplay → Combat (or the closest available combat
  category)
- **Short summary:** CommonLibSSE-NG rebuild of MaxSu's Better Power Attack
  Direction Control for Skyrim SE/AE 1.5.97, 1.6.1170 and 1.7.104, with
  optional Simple Power Attack compatibility. DLL-only package: install the
  original mod first.
- **Source code:** <https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG>
- **License:** GPL-3.0-or-later (original MaxSu source: MIT; CommonLibSSE-NG:
  GPL-3.0-or-later with exceptions)
- **AI disclosure tag:** AI-Generated Content (see the disclosure section below)

## Requirements field

Add these to the Nexus **Requirements** section where the site allows links:

1. **SKSE64** (matching runtime): <https://skse.silverlock.org/>
   - 1.5.97 → SKSE64 2.0.20
   - 1.6.1170 → SKSE64 2.2.8
   - 1.7.104 → SKSE64 2.3.1
2. **Address Library for SKSE Plugins** by meh321:
   <https://www.nexusmods.com/skyrimspecialedition/mods/32444>
3. **Better Power Attack Direction Control - SSE** by MaxSu / Maxsu (required —
   supplies the original ESP and INI):
   <https://www.nexusmods.com/skyrimspecialedition/mods/49648>
4. **Optional — Simple Power Attack SKSE** by Bottle:
   <https://www.nexusmods.com/skyrimspecialedition/mods/175093>
   - Optional prerequisite of Simple Power Attack: **SKSE Menu Framework**:
     <https://www.nexusmods.com/skyrimspecialedition/mods/120352>
5. **Skyrim Special Edition / Anniversary Edition** 1.5.97, 1.6.1170 or 1.7.104

## Description (paste the BBCode block below)

```bbcode
[center][size=5][b]MaxSu Power Attack Direction Control — CommonLibSSE-NG[/b][/size]
[size=4]Skyrim Special Edition / Anniversary Edition 1.5.97 · 1.6.1170 · 1.7.104[/size][/center]

[b]Overview[/b]
This is a CommonLibSSE-NG rebuild and maintenance update of [url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]MaxSu's Better Power Attack Direction Control - SSE[/url]. It keeps the original direction logic (keyboard/gamepad direction written to the ESP's 0xD61 global), the TDM compatibility branch, and adds an optional compatibility fix for [url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Simple Power Attack SKSE[/url].

[b]DLL-only package[/b]
To respect the original authors, this download does not include the original ESP or INI files. Install [url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]Better Power Attack Direction Control - SSE[/url] first and keep its ESP and INI in place; this package only replaces [b]SKSE/Plugins/MaxsuPowerAttackControl.dll[/b]. README, GPL license text, third-party notices and checksums are included.

[b]Requirements[/b]
[list]
[*][url=https://skse.silverlock.org/]SKSE64[/url] matching your runtime: 2.0.20 (1.5.97), 2.2.8 (1.6.1170), 2.3.1 (1.7.104)
[*][url=https://www.nexusmods.com/skyrimspecialedition/mods/32444]Address Library for SKSE Plugins[/url] by meh321
[*][url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]Better Power Attack Direction Control - SSE[/url] by MaxSu / Maxsu — required for its ESP and INI
[*]Optional: [url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Simple Power Attack SKSE[/url] by Bottle — needed for the forward one-handed power attack fix. Simple Power Attack itself requires [url=https://www.nexusmods.com/skyrimspecialedition/mods/120352]SKSE Menu Framework[/url].
[/list]

[b]Installation[/b]
[list=1]
[*]Install SKSE64 and Address Library for your game version.
[*]Install [url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]Better Power Attack Direction Control - SSE[/url] in MO2 and keep Maxsu_PowerAttackControl.esp enabled. Do not rename the ESP (the plugin looks up 0xD61 inside it).
[*]Install this archive as a separate mod in MO2 and place it below the original mod so it overwrites only SKSE/Plugins/MaxsuPowerAttackControl.dll. The original INI remains in use.
[*](Optional) Install Simple Power Attack SKSE and its prerequisites. Configure its power attack key in the SKSE Menu Framework in-game menu.
[/list]

[b]Features[/b]
[list]
[*]One address-library DLL for Skyrim SE/AE 1.5.97, 1.6.1170 and 1.7.104, paired with the matching SKSE64 and Address Library.
[*]Preserves the original direction logic and TDM compatibility branch.
[*]Optional [url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Simple Power Attack SKSE[/url] compatibility: redirects the TESActionData::Process call sites, blocks repeated one-handed forward power attack submissions during the whole attack, waits for the second attackStop (true behavior-graph reset) before allowing the next one, and buffers one press made during the reset window. Other directions, two-handed weapons and setups without Simple Power Attack are unaffected. If an unsupported SPA build is found, the plugin writes an error to the log and shows an in-game message instead of failing silently.
[*]Other one-key power attack mods (SKSEPowerAttack.dll): lightweight direction-input sync only.
[*]Pure gate state machine covered by unit tests; info logs are flushed every second.
[/list]

[b]Compatibility notes[/b]
[list]
[*]Simple Power Attack compatibility was verified against SimplePowerAttack.dll build 1.0.0.0. Other SPA builds may show the pattern-mismatch message.
[*]Do not keep the old MaxsuPowerAttackControl.dll alongside this one; this package replaces it.
[*]1.5.97 with a best-of-both-worlds downgrade master also needs Backported Extended ESL Support (BEES) 1.3.
[/list]

[b]Logs[/b]
Documents\My Games\Skyrim Special Edition\SKSE\MaxSuPowerAttackControl.log

[b]Credits and thank you[/b]
Thank you to the authors whose work made this release possible:
[list]
[*][b]MaxSu / Maxsu[/b] — original [url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]Better Power Attack Direction Control - SSE[/url] and its [url=https://github.com/max-su-2019/MaxSuPowerAttackControl-SSE]source code[/url].
[*][b]Bottle[/b] and [b]jarari[/b] ([url=https://www.nexusmods.com/profile/jarari]Nexus profile[/url]) — [url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Simple Power Attack SKSE[/url] ([url=https://github.com/InTheBottle/Simple-Power-Attack]source code[/url]); this release interacts with it at runtime and does not redistribute its files.
[*][b]meh321[/b] — [url=https://www.nexusmods.com/skyrimspecialedition/mods/32444]Address Library for SKSE Plugins[/url].
[*][b]The SKSE team[/b] — [url=https://skse.silverlock.org/]Skyrim Script Extender[/url].
[*][b]Ryan-rsm-McKenzie[/b], [b]alandtse[/b] and the [url=https://github.com/alandtse/CommonLibSSE-NG]CommonLibSSE-NG contributors[/url] — CommonLibSSE / CommonLibSSE-NG.
[*][b]Nukem9[/b] — [url=https://github.com/Nukem9/skyrimse-backported-esl-support]Backported Extended ESL Support[/url] (referenced for the 1.5.97 test setup).
[*][b]Bethesda Game Studios[/b] — The Elder Scrolls V: Skyrim Special Edition.
[/list]

[b]Source code, license and permissions[/b]
This project is licensed under the [b]GNU GPL v3.0 or later[/b]. Source code: [url=https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG]GitHub — MaxSuPowerAttackControl-NG[/url]. The original MaxSu source is MIT-licensed; CommonLibSSE-NG is GPL-3.0-or-later with the Modding Exception and GPL-3.0 Linking Exception. Full texts are in LICENSE, LICENSES/ and THIRD_PARTY_NOTICES.md. You may reuse and redistribute under GPL-3.0-or-later with attribution; please keep the original credit links.

[b]AI disclosure — AI-Generated Content[/b]
The 0.3.2.0–0.3.3.0 code changes, tests and documentation were produced with generative AI assistance (DeepSeek). The original MaxSu code is human-authored. The maintainer specified requirements, tested the builds and approved the release. The source history and license texts are public in the repository linked above.

[b]Changelog[/b]
[b]0.3.3.0[/b] — one DLL verified on 1.5.97 / 1.6.1170 / 1.7.104; improved Simple Power Attack forward one-handed power attack gate with second-attackStop reset detection and reset-window buffering; logs flush every second; DLL-only distribution with complete GPL/MIT/CommonLibSSE-NG notices.
[b]0.3.2.0[/b] — CommonLibSSE-NG rebuild and initial Simple Power Attack forward power attack fix.
```

## File description (Files tab)

DLL-only main file for **MaxSu Power Attack Direction Control NG 0.3.3.0**.

Requires the original [Better Power Attack Direction Control - SSE](https://www.nexusmods.com/skyrimspecialedition/mods/49648)
for its ESP and INI; install that first, then let this archive overwrite only
`SKSE/Plugins/MaxsuPowerAttackControl.dll`. Includes README, GPL-3.0 license,
third-party notices, bundled CommonLibSSE-NG license texts, and SHA256SUMS.

## Permissions and credits field (suggested answers)

- **Credits:** MaxSu / Maxsu (original mod and source); Bottle and jarari
  (Simple Power Attack SKSE); meh321 (Address Library for SKSE Plugins); SKSE
  team; Ryan-rsm-McKenzie, alandtse and CommonLibSSE-NG contributors; Nukem9
  (BEES, test setup reference); Bethesda Game Studios (Skyrim Special Edition).
- **Permissions:** use, modify and redistribute are allowed under
  **GPL-3.0-or-later** with attribution and the original notices preserved.
  Keep the original mod link, the Simple Power Attack link and the source-code
  link. No original ESP, INI, or Simple Power Attack files are redistributed
  by this mod.
- **AI disclosure:** select **AI-Generated Content** for the mod files / AI
  involvement. If Nexus also asks about the description text, the same
  disclosure applies: the description was drafted with AI assistance and
  reviewed by the maintainer.

## Note on original-mod permissions

The original Nexus page for mod 49648 was not reachable when the license audit
was performed. This release avoids redistributing the original ESP/INI and
requires users to install the original mod. An author permission conversation
with MaxSu is still recommended if Nexus moderation asks about derivative
permissions; the original GitHub source is MIT-licensed, and this project's
own code is GPL-3.0-or-later.
