# MaxSu Power Attack Direction Control — CommonLibSSE-NG 重编译版

适用于 The Elder Scrolls V: Skyrim Special Edition **1.5.97（SE）**、**1.6.1170（AE）**、**1.7.104（AE）**：同一份 DLL 配合对应版本的 SKSE64 与 Address Library for SKSE Plugins 使用。VR 不在此构建的范围内。

本仓库是对 MaxSu 的 *MaxSu Power Attack Direction Control* 的 CommonLibSSE-NG 重编译与功能维护（当前版本 **0.3.3.0**）。

## 版本兼容性

| 游戏运行时 | SKSE64 | Address Library 文件 | 状态 |
| --- | --- | --- | --- |
| 1.7.104.0 | 2.3.1 (`skse64_1_7_104.dll`) | `versionlib-1-7-104-0.bin`（format 5） | 实机验证：主菜单正常；`loaded correctly (00030030)`；钩子安装；SPA 门控安装成功 |
| 1.6.1170.0 | 2.2.8 (`skse64_1_6_1170.dll`) | `versionlib-1-6-1170-0.bin`（format 2） | 实机验证：同上 |
| 1.5.97.0 | 2.0.20 (`skse64_1_5_97.dll`) | `version-1-5-97-0.bin`（format 1） | 静态核对通过（地址存在）；本机没有 1.5.97 的 exe，**未实机** |

为什么一份 DLL 能覆盖三个运行时：

- `SKSEPluginInfo` 使用 `RuntimeCompatibility = AddressLibrary`、`StructCompatibility = Independent`；启动时由 Address Library 的 ID→地址数据库解析 `REL::RelocationID`，DLL 里不写死各版本的函数地址。
- 1.7.99 起 `PlayerInputHandler` 的 vtable 多了两个虚函数槽位，代码里用的是 `REL::VersionShift(0x4, RE::PlayerInputHandler::kAE1799AddedVFuncCount, SKSE::RUNTIME_SSE_1_7_99)`，由 CommonLibSSE-NG 按运行时切换槽位（1.5.97 / 1.6.x 为 `0x4`，1.7.99+ 为 `0x6`）。
- 本次构建 `ENABLE_SKYRIM_SE=ON`、`ENABLE_SKYRIM_AE=ON`、`ENABLE_SKYRIM_VR=OFF`；测试时用到的地址（40551、41557 与两张 vtable 的 VariantID）在 1.5.97、1.6.1170、1.7.104 的地址库里都存在。
- 1.5.97 与 1.6.1170/1.7.104 的 SKSE 本身不同（2.0.20 / 2.2.8 / 2.3.1），必须安装与游戏版本匹配的 SKSE64；DLL 不用换。

## 功能

- 保留原版行为：根据键盘/手柄方向判定重击方向，并写入 ESP 内全局变量 `0xD61`。
- 保留原版 TDM（True Directional Movement）兼容分支。
- **Simple Power Attack SKSE 兼容（可选、自动启用）**
  - 当检测到 `SimplePowerAttack.dll`（已验证 1.0.0.0 构建）时，在 `PerformAction` 中重定向 `TESActionData::Process()` 调用点。
  - 单手武器向前重击：在整个攻击状态机（起手/挥砍/命中/收招/后摇，即所有非 `kNone` 状态）期间拦截重复提交；`kNone` 下仍要等到前向重击的**第二次 `attackStop`**（行为图真正复位）才重新放行。
  - 在复位窗口内（第一次 `attackStop` 之后、第二次之前）被拦下的那一次前向按键会被缓冲一次，并在复位完成时自动提交；连按不会丢失最后一次有效输入，也不会在动作未结束时重启。
  - 其他方向重击、双手武器以及未安装 Simple Power Attack 的情况不受该门控影响。
  - 若检测到 `SimplePowerAttack.dll` 但无法定位其 `Process` 调用点（例如游戏或 SPA 更新后代码形态变化），会在日志写入 `error` 并在游戏内弹出提示框，不会静默失效。
- **其他一键重击模型**（`SKSEPowerAttack.dll`）：仅安装轻量级方向同步输入监听，不启用 SPA 门控。
- 单手武器分类只使用一处实现；诊断日志默认输出 `info` 级别，详细门控/动画事件为 `debug` 级别。
- 日志每秒刷盘（0.3.3.0 起），不用等正常退出游戏就能看 `info` 日志。

## 发布包文件（按 Data 目录结构）

```
Maxsu_PowerAttackControl.esp                 （原版 ESP，未改动）
SKSE/Plugins/MaxsuPowerAttackControl.dll     （CommonLibSSE-NG 重新编译，0.3.3.0）
SKSE/Plugins/MaxsuPowerAttackControl.ini     （原版 INI，未改动）
```

> 不要修改 ESP 文件名，否则插件找不到其中的 `0xD61` 全局变量。

## 安装

1. 安装与所用游戏版本匹配的 SKSE64 与 Address Library for SKSE Plugins（见上表）。
2. 在 MO2 中将发布包内容作为普通 Mod 安装并启用；将本模组放在会修改同类重击行为的 Mod 之后加载。
3. 启动游戏前确认 `SimplePowerAttack.dll` 与 `MaxsuPowerAttackControl.dll` 均在加载列表中。

## 配置（与原版一致）

`SKSE/Plugins/MaxsuPowerAttackControl.ini`：

- `[Main] EnableDebugMessage = 0`：设为 `1` 时日志输出调试信息（`[calib]`、`[anim]`、`[spa-gate]`、`[spa-buffer]` 等）。
- `[GamePad] LeftStickThreshold = 0.25`：手柄左摇杆方向判定阈值，有效范围 `0 < 值 < 1`。

## 日志

路径：`文档\My Games\Skyrim Special Edition\SKSE\MaxSuPowerAttackControl.log`

正常加载时可看到：

- `MaxSuPowerAttackControl v0.3.3.0`
- `MaxSuPowerAttackControl loaded`
- `Hook Power Attack Control!`
- `[spa-gate] installed: SPA version=..., ...`（同时加载 SPA 时）

如果看到 `[spa-gate] ... failed` 或游戏内弹出 "SimplePowerAttack hook could not be installed"，说明当前 SPA 构建不受支持，前向重击修复未生效。

## 多版本实测方法（本次兼容性验证）

1. SKSE：1.6.1170 用 SKSE64 2.2.8；1.7.104 需要 SKSE64 2.3.1。当时 Nexus 的 2.3.1 下载被 Cloudflare 拦截、GitHub 只有源码，所以 2.3.1 用官方源码 tag `v2.3.1`（配合 common 库）以 MSVC 2022 自行构建了 `skse64_1_7_104.dll`、`skse64_loader.exe`、`skse64_steam_loader.dll`；1.6.1170 用原有 2.2.8。
2. 备份游戏文件：`SkyrimSE.exe`、`SkyrimSELauncher.exe`、`Data\Skyrim - Shaders.bsa` 及四个 SKSE 根目录文件；测试前核对当前文件与备份的 SHA-256 一致。
3. 最小环境（不复用大整合的 load order）：`Data\` 只放 `Maxsu_PowerAttackControl.esp`、`SKSE\Plugins\` 放本 DLL、INI、`SimplePowerAttack.dll`（1.0.0.0）与该运行时的 Address Library 文件；`Plugins.txt` 只启用 `Skyrim.esm`、`Update.esm`、`Maxsu_PowerAttackControl.esp`；`Data\Scripts` 沿用原有 SKSE 脚本。
4. 直接以游戏目录为工作目录运行对应版本的 `skse64_loader.exe`，等主菜单出现（截图确认）。
5. 看两份日志：SKSE 日志应显示 `SKSE64 runtime: initialize (version = 2.3.1 / 2.2.8 …)`、`plugin MaxsuPowerAttackControl.dll (… 00030030) loaded correctly`；本插件日志应有 `Data Load CallBack Trigger!`、`Hook Power Attack Control!`、`[spa-gate] … installed`。
6. 关闭游戏并逐项还原（游戏 exe、SKSE 文件、`Plugins.txt`、日志、`Data\SKSE` 等）；本机现在是还原后的原始 1.6.1170 环境。

1.5.97 只做了第 1 步和地址库静态核对：本机没有 1.5.97 的 `SkyrimSE.exe`，无法启动验证。要做到实机验证，需要一份 1.5.97 的 exe（如 Steam depot 旧版本）+ SKSE64 2.0.20 + `version-1-5-97-0.bin` 再走上面的流程。

## 构建

依赖：

- Visual Studio 2022 Build Tools（MSVC，C++23）
- CMake 3.21+、Ninja
- vcpkg（`x64-windows-static`，含 spdlog、fmt、DirectXTK）
- 本地 CommonLibSSE-NG 源码（含静态库，默认路径 `C:/ftlib/CommonLibSSE-NG`）

```bat
:: 按本机路径调整 build.bat 中的 VC / SDK / vcpkg / CommonLibSSE-NG 路径后
build.bat
```

或直接使用 CMake（关闭 VR、打开 SE 与 AE 目标；同一构建产物同时给 1.6.1170 和 1.7.104 使用）：

```bat
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
  -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF ^
  -DCOMMONLIBSSE_NG_DIR=<CommonLibSSE-NG 路径>
cmake --build build
```

产物：`build\MaxsuPowerAttackControl.dll`。

## 测试

`ForwardAttackGate` 是纯 C++ 状态机（`include/ForwardAttackGate.h`），单元测试位于 `tests/GateStateTests.cpp`，不依赖 RE/SKSE：

```bat
ctest --test-dir build --output-on-failure
```

也可以直接编译运行：

```bat
cl /nologo /EHsc /std:c++latest /utf-8 /O2 /DNDEBUG /I include tests\GateStateTests.cpp /Fe:build\gate_state_tests.exe /Fo:build\gate_state_tests.obj
build\gate_state_tests.exe
```

## 致谢与许可

- 原 Mod：MaxSu Power Attack Direction Control（MaxSu）
- 基础库：CommonLibSSE-NG（Ryan-rsm-McKenzie 等）
- 本重编译与维护代码按仓库内 `LICENSE` 发布。
