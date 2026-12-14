# MaxSu Power Attack Direction Control — CommonLibSSE-NG 重编译版

适用于 The Elder Scrolls V: Skyrim Special Edition **1.6.1170 (AE)**、对应的 SKSE64 2.2.x 与 Address Library for SKSE Plugins。

本仓库是对 MaxSu 的 *MaxSu Power Attack Direction Control* 的 CommonLibSSE-NG 重编译与功能维护（当前版本 **0.3.2.0**）。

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

## 发布包文件（按 Data 目录结构）

```
Maxsu_PowerAttackControl.esp                 （原版 ESP，未改动）
SKSE/Plugins/MaxsuPowerAttackControl.dll     （CommonLibSSE-NG 重新编译，0.3.2.0）
SKSE/Plugins/MaxsuPowerAttackControl.ini     （原版 INI，未改动）
```

> 不要修改 ESP 文件名，否则插件找不到其中的 `0xD61` 全局变量。

## 安装

1. 确保已安装 SKSE64（对应 1.6.1170）与 Address Library for SKSE Plugins。
2. 在 MO2 中将发布包内容作为普通 Mod 安装并启用；将本模组放在会修改同类重击行为的 Mod 之后加载。
3. 启动游戏前确认 `SimplePowerAttack.dll` 与 `MaxsuPowerAttackControl.dll` 均在加载列表中。

## 配置（与原版一致）

`SKSE/Plugins/MaxsuPowerAttackControl.ini`：

- `[Main] EnableDebugMessage = 0`：设为 `1` 时日志输出调试信息（`[calib]`、`[anim]`、`[spa-gate]`、`[spa-buffer]` 等）。
- `[GamePad] LeftStickThreshold = 0.25`：手柄左摇杆方向判定阈值，有效范围 `0 < 值 < 1`。

## 日志

路径：`文档\My Games\Skyrim Special Edition\SKSE\MaxSuPowerAttackControl.log`

正常加载时可看到：

- `MaxSuPowerAttackControl loaded`
- `Hook Power Attack Control!`
- `[spa-gate] installed: SPA version=..., ...`（同时加载 SPA 时）

如果看到 `[spa-gate] ... failed` 或游戏内弹出 "SimplePowerAttack hook could not be installed"，说明当前 SPA 构建不受支持，前向重击修复未生效。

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

或直接使用 CMake：

```bat
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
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
