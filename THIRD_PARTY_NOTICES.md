# Third-Party Notices and Licenses

Project: **MaxSu Power Attack Direction Control — CommonLibSSE-NG rebuild**  
Version: **0.3.3.0**  
Source repository: <https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG>

This file describes the licensing of the project and of third-party components it
uses. It is provided together with the full license texts in `LICENSE` and
`LICENSES/`.

## 1. Project license — GPL-3.0-or-later

The rebuilt and maintained code in this repository is licensed under the **GNU
General Public License, version 3 or (at your option) any later version
(GPL-3.0-or-later)**. The complete license text is in [`LICENSE`](LICENSE).

This program is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

Copyright (C) 2026 MaxSuPowerAttackControl-NG contributors.

## 2. Original mod source — MIT License

This project is a rebuild and maintenance update of **MaxSu Power Attack
Direction Control** (Nexus Mods: *Better Power Attack Direction Control - SSE*),
originally by **MaxSu / Maxsu**:

- Nexus Mods: <https://www.nexusmods.com/skyrimspecialedition/mods/49648>
- Source code: <https://github.com/max-su-2019/MaxSuPowerAttackControl-SSE>
- Original license: **MIT License**, Copyright (c) 2019 Ryan-rsm-McKenzie
- Full original license text: [`LICENSES/MIT.txt`](LICENSES/MIT.txt)

The original MIT copyright notice and permission notice are retained in this
repository and in the release package as required by the MIT License.

The original mod's `Maxsu_PowerAttackControl.esp` and
`SKSE/Plugins/MaxsuPowerAttackControl.ini` data files are **not included** in
this project's release package. Users must obtain those files from the
original mod page. Only the rebuilt `MaxsuPowerAttackControl.dll` is
distributed here. The ESP file must keep its original name because the plugin
looks up the `0xD61` global variable inside it.

## 3. CommonLibSSE-NG — GPL-3.0-or-later with exceptions

This plugin is built against and statically links **CommonLibSSE-NG**:

- Project: <https://github.com/alandtse/CommonLibSSE-NG>
- License: **GPL-3.0-or-later WITH the Modding Exception AND the GPL-3.0
  Linking Exception (with Corresponding Source)**
- The license texts and exception notice are included unmodified in
  [`LICENSES/CommonLibSSE-NG/`](LICENSES/CommonLibSSE-NG/):
  - `COPYING.txt` — GNU GPL version 3
  - `EXCEPTIONS.md` — Modding Exception and GPL-3.0 Linking Exception
  - `LICENSE-MIT.txt` — legacy MIT license for the original CommonLibSSE code
    (Copyright (c) 2018 Ryan-rsm-McKenzie)
  - `LICENSE-hde64.txt` — license notice for the bundled hde64 component
  - `README.md` — CommonLibSSE-NG's legacy-license explanation

CommonLibSSE-NG's README states that a plugin that statically links it forms a
combined work and must itself be licensed under GPL-3.0-or-later (or a
GPL-compatible license). This project is therefore released under
GPL-3.0-or-later. The CommonLibSSE-NG exceptions remain available as part of
the third-party notices for the combined work.

## 4. Runtime software and prerequisites (not distributed here)

The following are separate works that are **not** included in this release
package. They are listed here for attribution and installation guidance:

- **The Elder Scrolls V: Skyrim Special Edition** — Bethesda Game Studios /
  Bethesda Softworks. All rights reserved by their respective owners.
- **SKSE64 (Skyrim Script Extender)** — SKSE team — <https://skse.silverlock.org/>
- **Address Library for SKSE Plugins** by meh321 —
  <https://www.nexusmods.com/skyrimspecialedition/mods/32444>
- **Better Power Attack Direction Control - SSE** by MaxSu / Maxsu —
  <https://www.nexusmods.com/skyrimspecialedition/mods/49648> (required
  original ESP and INI files)
- **Simple Power Attack SKSE** by Bottle, with credits to jarari —
  <https://www.nexusmods.com/skyrimspecialedition/mods/175093> and
  <https://github.com/InTheBottle/Simple-Power-Attack>. This plugin provides
  optional runtime compatibility with Simple Power Attack; no Simple Power
  Attack files are redistributed. Its prerequisite **SKSE Menu Framework** is
  available at <https://www.nexusmods.com/skyrimspecialedition/mods/120352>.
- **Backported Extended ESL Support (BEES)** by Nukem9 —
  <https://github.com/Nukem9/skyrimse-backported-esl-support>. Referenced only
  for the 1.5.97 best-of-both-worlds test setup; not distributed.

## 5. Source code and GPL compliance

The complete corresponding source code for the released DLL is available in
the public GitHub repository:

<https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG>

Release sources are identified by Git tags (for this release: `v0.3.3.0`). The
build uses the unmodified original ESP and INI from the original mod; those
files are not part of this repository or this package.

If you redistribute this DLL, or a modified version of it, under
GPL-3.0-or-later you must keep the license and notices, provide the
corresponding source code, and preserve the original MIT notice and attribution
links listed above.

## 6. AI disclosure

The 0.3.2.0–0.3.3.0 code changes, tests, and documentation were produced with
generative AI assistance (DeepSeek). The original MaxSu code is human-authored.
The maintainer specified the requirements, tested the builds, and approved the
release. See `README.md` and `NEXUS_PAGE.md` for the public disclosure text
used on Nexus Mods.
