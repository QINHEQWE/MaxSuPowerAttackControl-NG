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
[center][size=5][b]MaxSu Power Attack Direction Control — NG[/b][/size]
[size=4]Skyrim SE / AE · 1.5.97 · 1.6.1170 · 1.7.104[/size][/center]

[b]前置[/b]

先安装原 Mod：

[url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]Better Power Attack Direction Control - SSE[/url]

保留它的 ESP 和 INI。本包只替换 DLL。

需要 SKSE64 与 [url=https://www.nexusmods.com/skyrimspecialedition/mods/32444]Address Library[/url]。

可选：[url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Simple Power Attack SKSE[/url]（其前置为 [url=https://www.nexusmods.com/skyrimspecialedition/mods/120352]SKSE Menu Framework[/url]）。

[b]本包内容[/b]

[list]
[*]SKSE/Plugins/MaxsuPowerAttackControl.dll
[*]README、LICENSE、THIRD_PARTY_NOTICES、LICENSES、SHA256SUMS
[/list]

[b]源代码[/b]

[url=https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG]GitHub — MaxSuPowerAttackControl-NG[/url]

[b]许可[/b]

GPL-3.0-or-later。原 MaxSu 代码为 MIT。

[b]AI 披露[/b]

AI-Generated Content

[b]鸣谢[/b]

[list]
[*][url=https://www.nexusmods.com/skyrimspecialedition/mods/49648]MaxSu / Maxsu[/url] — 原 Mod 与 [url=https://github.com/max-su-2019/MaxSuPowerAttackControl-SSE]源码[/url]
[*][url=https://www.nexusmods.com/skyrimspecialedition/mods/175093]Bottle / jarari[/url] — Simple Power Attack SKSE
[*][url=https://www.nexusmods.com/skyrimspecialedition/mods/32444]meh321[/url] — Address Library
[*][url=https://skse.silverlock.org/]SKSE[/url] 团队
[*][url=https://github.com/alandtse/CommonLibSSE-NG]CommonLibSSE-NG[/url] 贡献者
[*]Bethesda Game Studios — Skyrim Special Edition
[/list]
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
