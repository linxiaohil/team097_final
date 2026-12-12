# team097 决赛策略

## 六强胜率与下载

守点与反制三方测试已完成。40 图、240 局按三图六局制排名，主动守点 marker_camp 第一（15/26），relay 第二（12/26），反制版 marker_denial 第三（12/26）。两张手绘图上，守点版对两个对手合计在 custom01 赢 7/8 局，在 custom02 赢 0/8 局。[完整成绩](RANKINGS.md#守点与反制三方循环) · [策略实验](results/marker-control/README.md)

七个策略在 custom01、custom02 两张手绘图上完成 84 局循环赛。relay、confluence_v3、expedition、comet 均赢下 8/12 组换位对决，再按单局胜场 15、14、13、12 排出前四。两图均使用晶核种子 1。[七队排名和交手矩阵](RANKINGS.md#七策略手绘图循环榜) · [合流三版逐局比分](results/handdrawn/README.md)

六个发布版本在同一批 40 张图上两两换位，各打 400 局。下表按单局胜率排序。六局制循环先比六局制胜场，平手时依次比较换位地图胜场、单局胜场和净分。[逐对交手矩阵](RANKINGS.md#逐对单局胜场) · [1,200 局原始记录](results/top-six/league.jsonl)

| 胜率名次 | 策略与说明 | 单局胜场 | 胜率 | 六局制胜场 | 循环名次 | 四文件下载 |
| ---: | --- | ---: | ---: | ---: | ---: | --- |
| 1 | [comet](variants/comet/README.md) | 231/400 | 57.75% | 39/65 | 3 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-comet/team097_final-strategy-comet.zip) |
| 1 | [relay](variants/relay/README.md) | 231/400 | 57.75% | 40/65 | 1 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-relay-doc1/team097_final-strategy-relay-doc1.zip) |
| 3 | [expedition](variants/expedition/README.md) | 220/400 | 55.00% | 37/65 | 4 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.3.0/team097_final-v1.3.0.zip) |
| 4 | [meridian](variants/meridian/README.md) | 213/400 | 53.25% | 40/65 | 2 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-meridian/team097_final-strategy-meridian.zip) |
| 5 | [equinox](variants/equinox/README.md) | 211/400 | 52.75% | 35/65 | 5 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-equinox/team097_final-strategy-equinox.zip) |
| 6 | [anneal](variants/anneal/README.md) | 94/400 | 23.50% | 4/65 | 6 | [下载 ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.2.0/team097_final-v1.2.0.zip) |

合流候选 **confluence** 单独对阵上表循环前三名，在另一批 40 张图上赢 relay 41/80、meridian 36/80、comet 35/80。完整六强排名采用上表的共同赛程。[下载 confluence ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence/team097_final-strategy-confluence.zip) · [策略说明](variants/confluence/README.md) · [逐局结果](results/fusion/confluence-40.jsonl)

**合流二版 confluence_v2** 扩大普通围地搜索预算。在与一版相同的 40 张开发图上，对 relay 赢 45/80（56.25%）、meridian 39/80（48.75%）、comet 44/80（55.00%），合计 128/240（53.33%）。三图六局制分别赢 7/13、5/13、7/13。[下载二版 ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence_v2/team097_final-strategy-confluence_v2.zip) · [策略说明](variants/confluence_v2/README.md) · [同图迭代报告](results/fusion/README.md)

**当前默认参赛版为 v1.3.0 `expedition`。** 它从决赛 anneal 派生，按终局净分调整夺地价值，并跨回合保存、复核争核和闭合路线。六图四强循环位列第一。51 张预留地图独立验收中，对 anneal、neural 和 adaptive_exposure 的单局胜率分别为 **81.4%、70.6%、72.5%**，换位地图胜率分别为 **94.1%、82.4%、76.5%**。三个对手的单局与换位胜率同时超过 80% 的目标尚未达成。[四文件提交包](https://github.com/linxiaohil/team097_final/releases/download/v1.3.0/team097_final-v1.3.0.zip) · [对战排名](RANKINGS.md) · [迭代报告](results/championship/README.md)

## 决赛版本记录

**合流三版 confluence_v3** 提高了截断持核对手的估值，沿用二版的 40 张图，对 relay、meridian、comet 分别赢 45/80、39/80、45/80，合计 129/240（53.75%）。比二版多赢一局，六局制胜场相同。[四文件下载](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence_v3-doc1/team097_final-strategy-confluence_v3-doc1.zip) · [策略说明](variants/confluence_v3/README.md) · [同图对照](results/fusion/README.md)

第三轮实验版 `comet` 在 200 张预留随机图、1,200 局中，对三个基线的单局胜率为 **79.0%～79.25%**，同图换位胜率为 **85.0%～89.0%**。三个单局胜率均未超过 80%，双门槛尚未达成。[200 图结果及复现](results/championship/README.md#第三轮-200-图扩展验收)

本仓库只收录决赛策略、发布记录和决赛规则下的对战结果。初赛标签用于追溯决赛策略的来源。每次发布决赛版本时，在表首补充日期、标签、改动和对应提交。

| 日期 | 版本或阶段 | 更新内容 | 对应提交 |
| --- | --- | --- | --- |
| 2026-12-12 | marker_camp、marker_denial 双路线预发布 | 两版从决赛 relay 派生。前者经营标记并在持核后扩张，后者识别驻守并按公开轮换选择争夺区域。 | [两版源码冻结](https://github.com/linxiaohil/team097_final/commit/8d1f21a) |
| 2026-12-12 | [relay_recall 紧急返程](https://github.com/linxiaohil/team097_final/releases/tag/strategy-relay_recall) | 从决赛 relay 派生。两图 36 局被持核者截断 8 次，单局 20 胜。40 图对合流三版赢 38/80 局。 | [冻结策略 b0c3088](https://github.com/linxiaohil/team097_final/commit/b0c3088) · [实验报告](results/core-defense/README.md) |
| 2026-12-12 | relay、confluence_v3 参赛说明 | 两个四文件包各附当前策略的中文实现说明、算例、使用方法与依赖。 | [relay 四文件快照](https://github.com/linxiaohil/team097_final/tree/strategy-relay-doc1) · [confluence_v3 四文件快照](https://github.com/linxiaohil/team097_final/tree/strategy-confluence_v3-doc1) |
| 2026-12-12 | [合流三版](https://github.com/linxiaohil/team097_final/releases/tag/strategy-confluence_v3) | 从决赛合流二版派生，按继承的可用持核时长评估截断。同图对 comet 多赢一局。 | [冻结策略 4a2bc93](https://github.com/linxiaohil/team097_final/commit/4a2bc93) |
| 2026-12-12 | [合流二版](https://github.com/linxiaohil/team097_final/releases/tag/strategy-confluence_v2) | 从决赛 confluence 派生，扩大闭环精算、局部改进及退火预算。同图换位比一版多赢 16 局。 | [冻结策略 2a9dfd6](https://github.com/linxiaohil/team097_final/commit/2a9dfd6) |
| 2026-12-12 | [v1.3.0 路线复核与净分估价](https://github.com/linxiaohil/team097_final/releases/tag/v1.3.0) | 发布 expedition。8 图复赛以最弱对阵单局胜率胜出，另在 6 图四强循环与 51 图独立验收中核对。 | [试验冻结 8fd3ecf](https://github.com/linxiaohil/team097_final/commit/8fd3ecf) · [发布快照](https://github.com/linxiaohil/team097_final/tree/v1.3.0) |
| 2026-12-12 | [v1.2.0 退火与方向预测](https://github.com/linxiaohil/team097_final/releases/tag/v1.2.0) | 加入退火、神经网络、赏金战术及 Python 独立重写。51 图确认两名候选，选择 anneal。编译与对局各限 6，支持按座位恢复测试。 | [冻结策略 92ee3d9](https://github.com/linxiaohil/team097_final/commit/92ee3d922109d3aae4ba762c62ced8b6526b0bae) · [发布快照](https://github.com/linxiaohil/team097_final/tree/v1.2.0) |
| 2026-12-12 | [v1.1.0 搜索预算](https://github.com/linxiaohil/team097_final/releases/tag/v1.1.0) | 默认提交改为 adaptive_exposure，另存低预算版。完成 6 张开发图和 51 张预留图的换位对照，清理四个开发候选目录。 | [冻结策略 f37d342](https://github.com/linxiaohil/team097_final/commit/f37d3422c8b865e3c84783cd2c3238e02ab7756f) · [发布快照](https://github.com/linxiaohil/team097_final/tree/v1.1.0) |
| 2026-12-11 | [v1.0.0 四文件发布包](https://github.com/linxiaohil/team097_final/releases/tag/v1.0.0) | 将已验收的 adaptive 打成独立包，替换首次发布的整仓 ZIP。七个决赛策略各有独立标签。 | [导出工具 264cbdc](https://github.com/linxiaohil/team097_final/commit/264cbdc1d2cf480f027a903f2c699b29d899ab79) · [adaptive 发布快照 d5b0440](https://github.com/linxiaohil/team097_final/commit/d5b04403094392b72dceae1d9d67cc280469a38c) |
| 2026-12-11 | v1.0.0 首次定版 | 从决赛 v3 派生主动争核版 core 和固定短圈版 tempo，再从 core 派生动态收圈版 adaptive。选定并冻结 adaptive 后，在六张预留地图上完成串行验收。 | [验收源码 6f4a212](https://github.com/linxiaohil/team097_final/commit/6f4a212f3b6b21587438c178a73979f250de97c6) |
| 2026-12-11 | 首轮决赛迁移 | 迁移 c12、v3、b2、v2，初始提交入口为 c12。适配持核两步移动、碰撞、闭合奖励与截断赏金，并完成同图换位对照。 | [首轮源码 d2a35ab](https://github.com/linxiaohil/team097_final/commit/d2a35abdf194d6e08ad32b86f66bd4e66ab27621) |

## 策略下载

每个 ZIP 都包含四个文件。将 `strategy.hpp`、`bot.json`、`CMakeLists.txt` 和该版 `README.md` 解压至决赛材料包的 `bots/<策略目录>/`，即可单独构建。

| Release | 策略说明 | 变更或来源 | 下载 |
| --- | --- | --- | --- |
| [strategy-marker_camp](https://github.com/linxiaohil/team097_final/releases/tag/strategy-marker_camp)（预发布） | [marker_camp](variants/marker_camp/README.md) | 争取标记周边领土、巡守、持核后扩大圈地。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-marker_camp/team097_final-strategy-marker_camp.zip) |
| [strategy-marker_denial](https://github.com/linxiaohil/team097_final/releases/tag/strategy-marker_denial)（预发布） | [marker_denial](variants/marker_denial/README.md) | 利用预告与三点轮换，在难以抢先拾核时转移起圈位置。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-marker_denial/team097_final-strategy-marker_denial.zip) |
| [strategy-relay_recall](https://github.com/linxiaohil/team097_final/releases/tag/strategy-relay_recall)（预发布） | [relay_recall](variants/relay_recall/README.md) | 已经拖线且持核敌人逼近时，枚举六回合内的安全返程。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-relay_recall/team097_final-strategy-relay_recall.zip) |
| [strategy-confluence_v3-doc1](https://github.com/linxiaohil/team097_final/releases/tag/strategy-confluence_v3-doc1)（预发布） | [confluence_v3](variants/confluence_v3/README.md) | 合流二版的持核截断实验，三组共赢 129/240 局。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence_v3-doc1/team097_final-strategy-confluence_v3-doc1.zip) |
| [strategy-confluence_v2](https://github.com/linxiaohil/team097_final/releases/tag/strategy-confluence_v2)（预发布） | [confluence_v2](variants/confluence_v2/README.md) | 合流的围地搜索预算实验，对 relay、meridian、comet 共赢 128/240 局。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence_v2/team097_final-strategy-confluence_v2.zip) |
| [strategy-confluence](https://github.com/linxiaohil/team097_final/releases/tag/strategy-confluence)（预发布） | [confluence](variants/confluence/README.md) | 结合 relay 的顺路拾核、comet 的双步返程与 meridian 的受威胁闭合。对六强赛前三名分别赢 41、36、35 局，每组 80 局。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-confluence/team097_final-strategy-confluence.zip) |
| [strategy-relay-doc1](https://github.com/linxiaohil/team097_final/releases/tag/strategy-relay-doc1)（预发布） | [relay](variants/relay/README.md) | 为沿途拾核后的剩余回合估价。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-relay-doc1/team097_final-strategy-relay-doc1.zip) |
| [strategy-comet](https://github.com/linxiaohil/team097_final/releases/tag/strategy-comet)（预发布） | [comet](variants/comet/README.md) | 分两段搜索拾核路径与持核返程。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-comet/team097_final-strategy-comet.zip) |
| [strategy-meridian](https://github.com/linxiaohil/team097_final/releases/tag/strategy-meridian)（预发布） | [meridian](variants/meridian/README.md) | 将被截赏金和丢核时间纳入回收轮廓的决策。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-meridian/team097_final-strategy-meridian.zip) |
| [strategy-equinox](https://github.com/linxiaohil/team097_final/releases/tag/strategy-equinox)（预发布） | [equinox](variants/equinox/README.md) | 旋转 1 号位局面，让两个座位从相同朝向规划。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/strategy-equinox/team097_final-strategy-equinox.zip) |
| [v1.3.0](https://github.com/linxiaohil/team097_final/releases/tag/v1.3.0) | [expedition](variants/expedition/README.md) | 从 anneal 派生，按净分估价闭合、增加争核预判并保存逐回合路线。 | [ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.3.0/team097_final-v1.3.0.zip) |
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

## 使用

把完整仓库放在材料包的 `bots/team097_final`。本地需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时还需在 PATH 中提供 `g++` 和 `mingw32-make`。平台按照材料包约定构建 `master` 分支。以下命令在材料包根目录运行，`team097_c12` 是材料包中保留的初赛原版，第三条使用同仓库的决赛版 b2。

```powershell
python -m engine team097_final team097_c12 --stage finals --seed 730
python -m engine team097_c12 team097_final --stage finals --seed 730
python -m engine team097_final bots/team097_final/variants/b2 --stage finals --seed 730
```

官方命令将单局保存至材料包的 `replays/`，本地可用 `index.html` 查看。策略使用 C++ 标准库，由本队初赛的闭环搜索与拦截源码迁移而来，裁判和 SDK 由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097)

在开发仓库根目录运行 `python -B tools/package_strategy.py c12 .bench/export/c12` 可从当前提交导出四文件目录。将 `c12` 换成其他策略名即可导出对应版本。

批量对战工具 `tools/matches.py` 先预编译并复用缓存，所有策略就绪后才开始对局。默认一次编译 1 个策略、一次运行 1 局。`--build-jobs` 和 `--jobs` 的上限均为 3，每个编译任务只用一个构建作业。每局完成后立即记录结果。中断后，在原命令末尾加 `--resume` 可补跑缺失座位。

每次修改策略后的对战默认抽取 **50 个不重复的随机种子**，三个对手共用同一批地图及晶核序列。同图换位后每个对手 100 局，共 300 局。省略 `--seeds` 即可使用此赛程，工具会在开赛前保存 `<结果文件>.seeds.json`。续跑时用原输出路径加 `--resume` 读取相同清单。逐对手报告单局胜率及两局换位对决胜率。

## 手绘决赛地图

编辑器随本地决赛材料包使用，位于材料包根目录的 `map-editor.html`，与回放页 `index.html` 同级。

校验通过后按「保存 JSON」。在本仓库根目录用 `--map-file` 指向下载的文件（路径可含空格），即可在同一张手绘图上交换出生点打两局。下面假设下载的地图在当前目录名为 `final-map.json`。

```powershell
python -B tools/matches.py --pair anneal neural --map-file "./final-map.json" --out .bench/manual-match.jsonl --replays .bench/manual-replays
```

手绘图模式默认晶核序列种子为 1。加 `--seeds 1 2 3` 可在同一张图上测试三种晶核序列，每个种子打两局。每局结果保存地图编号和原文件 SHA-256；续跑时使用同一份地图文件。回放可用材料包根目录的 `index.html` 打开。随机地图仍通过 `--seeds` 生成。
