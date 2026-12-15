# Nexus Mods 发布要求与上传清单

适用版本：**0.3.3.0**。对应发布包：
`MaxSuPowerAttackControl-NG-0.3.3.0.zip`。

## 1. 账号与凭证

- [ ] 免费 Nexus Mods 账号已登录，邮箱已验证。
- [ ] 建议开启两步验证（2FA）；登录与验证码请由你本人在浏览器完成。
- [ ] 上传是 Nexus 网页操作，不需要 API key；不要把密码、邮箱验证码或
  API key 发给 AI。
- [ ] GitHub 仓库已配置 SSH 推送；发布相关 commit 与 tag 由本地 git 推送。

## 2. 版权与许可（已在本仓库处理）

- [ ] 本项目代码：`LICENSE` = GNU GPL v3.0 全文，README 注明
  **GPL-3.0-or-later**。
- [ ] 原 MaxSu 源码的 **MIT License**（Copyright (c) 2019
  Ryan-rsm-McKenzie）保留在 `LICENSES/MIT.txt`。
- [ ] CommonLibSSE-NG 的 `COPYING.txt`、`EXCEPTIONS.md`、
  `LICENSE-MIT.txt`、`LICENSE-hde64.txt`、`README.md` 已纳入
  `LICENSES/CommonLibSSE-NG/`。
- [ ] `THIRD_PARTY_NOTICES.md` 说明第三方组件、链接与运行前置。
- [ ] 发布 ZIP 中**没有** `Maxsu_PowerAttackControl.esp`、
  `MaxsuPowerAttackControl.ini`，也没有 Simple Power Attack 或任何其他
  Mod 的文件。
- [ ] 页面描述注明：必须先安装原 Mod
  [Better Power Attack Direction Control - SSE](https://www.nexusmods.com/skyrimspecialedition/mods/49648)；
  本包只分发 DLL。
- [ ] 页面源码链接指向
  <https://github.com/QINHEQWE/MaxSuPowerAttackControl-NG>，并有对应
  `v0.3.3.0` tag；GPL 要求提供对应源码。
- [ ] 页面已致谢原 Mod 作者与前置 Mod 作者，并附可点击链接（见
  `NEXUS_PAGE.md` 的 Credits and thank you 段）。
- [ ] 原 Mod 49648 的 Nexus 权限页在上次核查时不可访问；若 Nexus 审核
  询问，说明 ESP/INI 不在包内、仅分发自写/自编译 DLL，并建议联系 MaxSu
  取得书面许可。原 GitHub 源码为 MIT；CommonLibSSE-NG 的许可强制本项目
  使用 GPL-3.0-or-later。

## 3. AI 披露（Nexus AI Policy 2026）

- [ ] 页面保留 AI 披露段落（已在 `NEXUS_PAGE.md` 的 Description 和 README
  中准备）。
- [ ] 发布表单中的 AI 标签选择 **AI-Generated Content**（0.3.2.0 起的
  代码改动、测试和文档由 DeepSeek AI 辅助生成；原 MaxSu 代码为人工编写）。
- [ ] 描述中说明：维护者提出需求、实测三个运行时并确认发布；源码公开可
  查。这符合 Nexus 对“生成式 AI 参与创作”的披露与可解释性要求。
- [ ] 若表单另外询问描述/截图是否 AI 生成：描述是 AI 辅助撰写的，如实
  勾选相应 AI 选项即可。

## 4. 上传文件检查

上传文件：`MaxSuPowerAttackControl-NG-0.3.3.0.zip`

压缩包内应包含且仅包含：

```text
SKSE/Plugins/MaxsuPowerAttackControl.dll
README.md
LICENSE
THIRD_PARTY_NOTICES.md
LICENSES/MIT.txt
LICENSES/CommonLibSSE-NG/COPYING.txt
LICENSES/CommonLibSSE-NG/EXCEPTIONS.md
LICENSES/CommonLibSSE-NG/LICENSE-MIT.txt
LICENSES/CommonLibSSE-NG/LICENSE-hde64.txt
LICENSES/CommonLibSSE-NG/README.md
SHA256SUMS.txt
```

- [ ] `SKSE/Plugins/MaxsuPowerAttackControl.dll` 的 SHA-256 与
  `SHA256SUMS.txt` 一致。
- [ ] ZIP 解压后不含 ESP、INI，也没有 `.pdb`、`.obj`、构建缓存等开发文件。
- [ ] `README.md` 的版本号、DLL 文件名与发布版本一致。
- [ ] ZIP 名称与页面版本号一致。

## 5. Nexus 页面操作顺序

1. 登录 Nexus Mods → Skyrim Special Edition → 上传 Mod（Upload mod）。
2. 游戏选 **Skyrim Special Edition**；标题、短简介、完整描述从
   `NEXUS_PAGE.md` 复制（Description 使用 BBCode 代码块）。
3. Requirements 字段按 `NEXUS_PAGE.md` 添加：
   - SKSE64（<https://skse.silverlock.org/>）
   - Address Library for SKSE Plugins（Mod 32444）
   - Better Power Attack Direction Control - SSE（Mod 49648）
   - 可选 Simple Power Attack SKSE（Mod 175093）及 SKSE Menu Framework
     （Mod 120352）
4. Permissions and credits 字段选择允许在 GPL-3.0-or-later 下使用、修改、
   再分发，保留署名；填写 MaxSu、Bottle/jarari、meh321、SKSE、CommonLibSSE-NG、
   Nukem9 的 credit。
5. AI 披露选择 **AI-Generated Content**，并在描述中保留 AI 段落。
6. Files 上传 `MaxSuPowerAttackControl-NG-0.3.3.0.zip`，设为 Main File；
   File description 使用 `NEXUS_PAGE.md` 的“File description”段。
7. 发布前预览页面：检查所有链接、许可文本、DLL 下载、版本号与源码链接。
8. 发布后把 GitHub 仓库链接、版本 tag 与 Nexus 页面互相链接；保留页面
   致谢和许可段落，不要删除。

## 6. 发布后维护

- 源码仓库打 tag `v0.3.3.0` 并保持可公开访问；后续版本继续同步 tag 与
  `LICENSES/`、`THIRD_PARTY_NOTICES.md`。
- 若 Simple Power Attack 或游戏更新导致 DLL 模式无法匹配，日志会报
  `[spa-gate] ... failed` 并弹窗；发布页面已提示此行为。
- 如原 Mod 作者提出授权/下架要求，立即沟通并按 Nexus 规则处理；不要恢复
  ESP/INI 到本包内，除非取得明确许可。
