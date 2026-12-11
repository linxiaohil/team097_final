# team097 决赛策略

**当前提交版为 adaptive（主动争核与限时收圈）。** 根目录的 `bot.json`、`CMakeLists.txt`、`strategy.hpp` 和本说明构成平台入口。根头文件选择 `variants/adaptive`，规划器在 `src/planner.hpp`。提交时保留完整仓库目录结构。[提交版策略说明](variants/adaptive/README.md)

六张调参后留出的随机图，每图换位，六种对手，共 72 局。提交版 **52 胜 20 负**，三图六局制 **9 胜 3 负**，双方零响应错误。四个决赛迁移版中，对 c12 为 6–6，对 v3 为 8–4，对 b2 为 5–7，对 v2 为 9–3。另两种陪练各为 12–0。正式固定地图尚未实测。[逐局结果、回放与复现命令](results/README.md)

## 决赛版本记录

本仓库只收录决赛策略、发布记录和决赛规则下的对战结果。初赛标签用于追溯决赛策略的来源。每次发布决赛版本时，在表首补充日期、标签、改动和对应提交。

| 日期 | 版本或阶段 | 更新内容 | 对应提交 |
| --- | --- | --- | --- |
| 2026-12-11 | [v1.0.0 四文件发布包](https://github.com/linxiaohil/team097_final/releases/tag/v1.0.0) | 将已验收的 adaptive 打成独立包，替换首次发布的整仓 ZIP。七个决赛策略各有独立标签。 | [导出工具 264cbdc](https://github.com/linxiaohil/team097_final/commit/264cbdc1d2cf480f027a903f2c699b29d899ab79) · [adaptive 发布快照 d5b0440](https://github.com/linxiaohil/team097_final/commit/d5b04403094392b72dceae1d9d67cc280469a38c) |
| 2026-12-11 | v1.0.0 首次定版 | 从决赛 v3 派生主动争核版 core 和固定短圈版 tempo，再从 core 派生动态收圈版 adaptive。选定并冻结 adaptive 后，在六张预留地图上完成串行验收。 | [验收源码 6f4a212](https://github.com/linxiaohil/team097_final/commit/6f4a212f3b6b21587438c178a73979f250de97c6) |
| 2026-12-11 | 首轮决赛迁移 | 迁移 c12、v3、b2、v2，初始提交入口为 c12。适配持核两步移动、碰撞、闭合奖励与截断赏金，并完成同图换位对照。 | [首轮源码 d2a35ab](https://github.com/linxiaohil/team097_final/commit/d2a35abdf194d6e08ad32b86f66bd4e66ab27621) |

## 策略入口

每个决赛标签的根目录都包含 `strategy.hpp`、`bot.json`、`CMakeLists.txt` 和该版 `README.md`，可在决赛材料包中单独构建。[下载当前参赛版 adaptive](https://github.com/linxiaohil/team097_final/releases/download/v1.0.0/team097_final-v1.0.0.zip)

| 决赛策略 | 对应初赛标签 | 迁移或派生关系 | 决赛发布标签 |
| --- | --- | --- | --- |
| [c12](variants/c12/README.md) | [strategy-c12](https://github.com/linxiaohil/team097/tree/strategy-c12) | 从初赛 c12 直接迁移，保留四边闭环搜索。 | [strategy-c12](https://github.com/linxiaohil/team097_final/tree/strategy-c12) |
| [v3](variants/v3/README.md) | [strategy-v3](https://github.com/linxiaohil/team097/tree/strategy-v3) | 从初赛 v3 直接迁移，根据敌方轮廓侵入己方领地的面值调整拦截深度。 | [strategy-v3](https://github.com/linxiaohil/team097_final/tree/strategy-v3) |
| [b2](variants/b2/README.md) | [strategy-b2](https://github.com/linxiaohil/team097/tree/strategy-b2) | 从初赛 b2 直接迁移，根据轮廓暴露时间和对手行为估算风险。 | [strategy-b2](https://github.com/linxiaohil/team097_final/tree/strategy-b2) |
| [v2](variants/v2/README.md) | [v2](https://github.com/linxiaohil/team097/tree/v2) | 从初赛 v2 直接迁移，以大圈反夺地为主，保留短距离截线。 | [strategy-v2](https://github.com/linxiaohil/team097_final/tree/strategy-v2) |
| [core](variants/core/README.md) | [strategy-v3](https://github.com/linxiaohil/team097/tree/strategy-v3) | 决赛新增，从决赛 v3 派生，比较争核、围地和截线的收益。 | [strategy-core](https://github.com/linxiaohil/team097_final/tree/strategy-core) |
| [tempo](variants/tempo/README.md) | [strategy-v3](https://github.com/linxiaohil/team097/tree/strategy-v3) | 决赛新增，从决赛 v3 派生，将闭环固定成本从 38 降到 16。 | [strategy-tempo](https://github.com/linxiaohil/team097_final/tree/strategy-tempo) |
| [adaptive](variants/adaptive/README.md) | [strategy-v3](https://github.com/linxiaohil/team097/tree/strategy-v3) | 决赛新增，由决赛 v3 经 core 派生。持核或临近终局时缩短收圈周期。 | [strategy-adaptive](https://github.com/linxiaohil/team097_final/tree/strategy-adaptive) · [v1.0.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.0.0) |

## 决赛决策

回合从 SDK 的 `turn.finals` 读取晶核持有者、时长、预告坐标与倒计时。两步运动在起步时确定，分别检查中间格和落点。初赛按领地周长扣分的估价已移除。现在按新增领地的面值估算闭环，持核时另加取整后的 30% 奖励。截线收益包含普通或逆风赏金和可能的晶核易主。

提交版在预告或落地时搜索最多 14 回合的争核路线，也检查当前轮廓的安全返程余量。常态闭环的固定成本为 38。持核或全局只剩 35 回合时降到 16，持核不超过 10 回合时降到 8。每回合根据裁判局面重算，对手抢先收线或双方同时闭合时，实际收益可能偏离规划值。

## 使用

把完整仓库放在材料包的 `bots/team097_final`。本地需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时还需在 PATH 中提供 `g++` 和 `mingw32-make`。平台按照材料包约定构建 `master` 分支。以下命令在材料包根目录运行，`team097_c12` 是材料包中保留的初赛原版，第三条使用同仓库的决赛版 b2。

```powershell
python -m engine team097_final team097_c12 --stage finals --seed 730
python -m engine team097_c12 team097_final --stage finals --seed 730
python -m engine team097_final bots/team097_final/variants/b2 --stage finals --seed 730
```

官方命令将单局保存至材料包的 `replays/`，本地可用 `index.html` 查看。策略使用 C++ 标准库，由本队初赛的闭环搜索与拦截源码迁移而来，裁判和 SDK 由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097)

在开发仓库根目录运行 `python -B tools/package_strategy.py c12 .bench/export/c12` 可从当前提交导出四文件目录。将 `c12` 换成其他策略名即可导出对应版本。
