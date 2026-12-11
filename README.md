# team097 决赛策略

**当前参赛版为 v1.2.0，默认策略为 `anneal`。** 模拟退火在 v1.1.0 的闭环搜索上允许暂时接受降分路线，并保存收益最高的安全候选。备用策略 `neural` 用旧决赛回放训练的轻量网络估算对手的下一步，调整轮廓暴露风险。[默认提交包](https://github.com/linxiaohil/team097_final/releases/download/v1.2.0/team097_final-v1.2.0.zip) · [神经网络版](https://github.com/linxiaohil/team097_final/releases/download/v1.2.0/team097_final-neural-v1.2.0.zip)

在同一批 51 张预留图上，对 v1.1.0、决赛 c12 和 b2 的换位胜场，退火版为 **31、37、36**，神经网络版为 **27、39、29**。三图六局制下，两种策略在三个对手上均合计赢 **40/51** 场。排名同时列出赛制和对手，随决赛结果更新。[决赛策略排名](RANKINGS.md) · [本轮实验与奖励分](results/finals-methods/README.md) · [v1.1.0 预算实验](results/search-budget/README.md)

## 决赛版本记录

本仓库只收录决赛策略、发布记录和决赛规则下的对战结果。初赛标签用于追溯决赛策略的来源。每次发布决赛版本时，在表首补充日期、标签、改动和对应提交。

| 日期 | 版本或阶段 | 更新内容 | 对应提交 |
| --- | --- | --- | --- |
| 2026-12-12 | [v1.2.0 退火与方向预测](https://github.com/linxiaohil/team097_final/releases/tag/v1.2.0) | 加入退火、神经网络、赏金战术及 Python 独立重写。51 图确认两名候选，选择 anneal。编译与对局各限 6，支持按座位恢复测试。 | [冻结策略 92ee3d9](https://github.com/linxiaohil/team097_final/commit/92ee3d922109d3aae4ba762c62ced8b6526b0bae) · [发布快照](https://github.com/linxiaohil/team097_final/tree/v1.2.0) |
| 2026-12-12 | [v1.1.0 搜索预算](https://github.com/linxiaohil/team097_final/releases/tag/v1.1.0) | 默认提交改为 adaptive_exposure，另存低预算版。完成 6 张开发图和 51 张预留图的换位对照，清理四个开发候选目录。 | [冻结策略 f37d342](https://github.com/linxiaohil/team097_final/commit/f37d3422c8b865e3c84783cd2c3238e02ab7756f) · [发布快照](https://github.com/linxiaohil/team097_final/tree/v1.1.0) |
| 2026-12-11 | [v1.0.0 四文件发布包](https://github.com/linxiaohil/team097_final/releases/tag/v1.0.0) | 将已验收的 adaptive 打成独立包，替换首次发布的整仓 ZIP。七个决赛策略各有独立标签。 | [导出工具 264cbdc](https://github.com/linxiaohil/team097_final/commit/264cbdc1d2cf480f027a903f2c699b29d899ab79) · [adaptive 发布快照 d5b0440](https://github.com/linxiaohil/team097_final/commit/d5b04403094392b72dceae1d9d67cc280469a38c) |
| 2026-12-11 | v1.0.0 首次定版 | 从决赛 v3 派生主动争核版 core 和固定短圈版 tempo，再从 core 派生动态收圈版 adaptive。选定并冻结 adaptive 后，在六张预留地图上完成串行验收。 | [验收源码 6f4a212](https://github.com/linxiaohil/team097_final/commit/6f4a212f3b6b21587438c178a73979f250de97c6) |
| 2026-12-11 | 首轮决赛迁移 | 迁移 c12、v3、b2、v2，初始提交入口为 c12。适配持核两步移动、碰撞、闭合奖励与截断赏金，并完成同图换位对照。 | [首轮源码 d2a35ab](https://github.com/linxiaohil/team097_final/commit/d2a35abdf194d6e08ad32b86f66bd4e66ab27621) |

## 策略下载

每个 ZIP 都包含四个文件。将 `strategy.hpp`、`bot.json`、`CMakeLists.txt` 和该版 `README.md` 解压至决赛材料包的 `bots/<策略目录>/`，即可单独构建。

| Release | 策略说明 | 变更或来源 | 下载 |
| --- | --- | --- | --- |
| [v1.2.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.2.0) | [anneal](variants/anneal/README.md) | 继承决赛 v1.1.0，将模拟退火用于闭环搜索，结合晶核、赏金和返程风险选路。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.2.0/team097_final-v1.2.0.zip) |
| [v1.2.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.2.0) | [neural](variants/neural/README.md) | 继承决赛 v1.1.0，从旧决赛回放学习对手下一步方向，按预测调整轮廓暴露风险。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.2.0/team097_final-neural-v1.2.0.zip) |
| [v1.1.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.1.0) | [adaptive_exposure](variants/adaptive_exposure/README.md) | 从决赛 adaptive 派生，加入 c12 四边闭环与 b2 暴露估价，扩大路线搜索。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.1.0/team097_final-v1.1.0.zip) |
| [strategy-adaptive_exposure_fast](https://github.com/linxiaohil/team097_final/releases/tag/strategy-adaptive_exposure_fast) | [adaptive_exposure_fast](variants/adaptive_exposure_fast/README.md) | 沿用 v1.1.0 算法，缩短搜索时限与迭代上限。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-adaptive_exposure_fast/team097_final-strategy-adaptive_exposure_fast.zip) |
| [v1.0.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.0.0) | [adaptive](variants/adaptive/README.md) | 从决赛 v3 经 core 派生，持核或临近终局时缩短收圈周期。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.0.0/team097_final-v1.0.0.zip) |
| [strategy-c12](https://github.com/linxiaohil/team097_final/releases/tag/strategy-c12) | [c12](variants/c12/README.md) | 迁移初赛实际参赛版本 c12，保留四边闭环搜索。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-c12/team097_final-strategy-c12.zip) |
| [strategy-v3](https://github.com/linxiaohil/team097_final/releases/tag/strategy-v3) | [v3](variants/v3/README.md) | 迁移初赛 v3，按敌线侵入己方领地的面值估算拦截收益。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-v3/team097_final-strategy-v3.zip) |
| [strategy-b2](https://github.com/linxiaohil/team097_final/releases/tag/strategy-b2) | [b2](variants/b2/README.md) | 迁移初赛 b2，根据轮廓暴露时长和对手切线倾向估算风险。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-b2/team097_final-strategy-b2.zip) |
| [strategy-v2](https://github.com/linxiaohil/team097_final/releases/tag/strategy-v2) | [v2](variants/v2/README.md) | 迁移初赛 v2，以大圈反夺地为主，保留短距离截线。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-v2/team097_final-strategy-v2.zip) |
| [strategy-core](https://github.com/linxiaohil/team097_final/releases/tag/strategy-core) | [core](variants/core/README.md) | 从决赛 v3 派生，比较主动争核、围地和截线的收益。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-core/team097_final-strategy-core.zip) |
| [strategy-tempo](https://github.com/linxiaohil/team097_final/releases/tag/strategy-tempo) | [tempo](variants/tempo/README.md) | 从决赛 v3 派生，把闭环固定成本从 38 降至 16。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-tempo/team097_final-strategy-tempo.zip) |

初赛实际参赛的 [c12](https://github.com/linxiaohil/team097/tree/strategy-c12) 以及 [v3](https://github.com/linxiaohil/team097/tree/strategy-v3)、[b2](https://github.com/linxiaohil/team097/tree/strategy-b2)、[v2](https://github.com/linxiaohil/team097/tree/v2) 的原始版本保存在初赛仓库。

决赛实验候选 [reward](variants/reward/README.md) 评估存活截断、易主及闭合收益，[hybrid](variants/hybrid/README.md) 将其与退火组合。[python_tactical](variants/python_tactical/README.md) 是用 Python SDK 实现的独立策略，使用 `bot.json`、`strategy.py`、`requirements.txt` 和 `README.md`。这三个候选的开发对照均可从排名页核对。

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

批量对战工具 `tools/matches.py` 先逐个预编译、复用缓存，所有策略就绪后才开始对局。默认一次编译 1 个策略、同时运行最多 5 局。`--build-jobs` 和 `--jobs` 均可选 1～5，每个编译任务只用一个构建作业。每局完成后立即记录结果。中断后，在原命令末尾加 `--resume` 可补跑缺失座位。

## 手绘决赛地图

编辑器随本地决赛材料包使用，位于材料包根目录的 `map-editor.html`，与回放页 `index.html` 同级。

校验通过后按「保存 JSON」。在本仓库根目录用 `--map-file` 指向下载的文件（路径可含空格），即可在同一张手绘图上交换出生点打两局。下面假设下载的地图在当前目录名为 `final-map.json`。

```powershell
python -B tools/matches.py --pair anneal neural --map-file "./final-map.json" --out .bench/manual-match.jsonl --replays .bench/manual-replays
```

手绘图模式默认晶核序列种子为 1。加 `--seeds 1 2 3` 可在同一张图上测试三种晶核序列，每个种子打两局。每局结果保存地图编号和原文件 SHA-256；续跑时使用同一份地图文件。回放可用材料包根目录的 `index.html` 打开。随机地图仍通过 `--seeds` 生成。

## 三方直接交手

2026-12-12 在三张新的随机决赛地图上互换座位，每对策略打满一场六局制。anneal 对 adaptive_exposure 为 4–2，对 neural 为 3–3，凭总分多 422 分胜出。neural 对 adaptive_exposure 为 4–2。本次 18 局全部打满，双方零响应错误。这组友谊赛单列于排名页。[逐局记录](results/head-to-head/20261212.jsonl) · [策略排名](RANKINGS.md)
