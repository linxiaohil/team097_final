# comet 决赛策略

本包是经过完整对战验收的实验候选。使用 C++17 启发式搜索，运行时只依赖赛事 SDK，无需下载权重或安装神经网络框架。它属于初赛 c12、v3、b2 的决赛闭环搜索谱系，经 adaptive_exposure、anneal 和 expedition 演进而来。[冻结源码](https://github.com/linxiaohil/team097_final/tree/bca1dd2/comet)

## 决策方法

从 relay 派生，把争核拆为两个阶段。先在缺陷、朝向、加速区和自有轮廓的约束下搜索最多 26 回合的拾取路线，再按持核后的真实两步移动搜索最多 13 回合的安全返程。估价包含返程后剩余的持核时间。每轮重看对手是否持续向标记接近，并复核保存的路线。短持核窗口会缩短收圈周期。

普通格和关键格分别值 1 和 3 分，夺取敌地时会同时减少对手的领土分。持核闭合还会将新占面值的 30% 向下取整，计入永久奖励。策略逐回合比较圈地、争核和截断对手轮廓的收益；截断方必须在该回合存活才能取得赏金。

## 对战验证

下表来自 200 张随机决赛地图，每张图交换座位、使用相同晶核种子。换位地图按两局整场规则计胜，六局制按种子升序每三图结算一场。三个对阵的单局胜率仍在 80% 以下。对手突然改线或同时闭合会使实际局面偏离预估；拾取和返程搜索也受时间和候选数限制。

| 对手 | 单局胜场 | 换位地图胜场 | 六局制胜场 |
| --- | ---: | ---: | ---: |
| anneal | 317/400（79.25%） | 170/200（85.0%） | 62/66 |
| neural | 316/400（79.0%） | 173/200（86.5%） | 62/66 |
| adaptive_exposure | 316/400（79.0%） | 178/200（89.0%） | 66/66 |

[逐局记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/comet-200.jsonl) · [验收与迭代说明](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/README.md)

## 解压与运行

把 ZIP 根目录的四个文件解压到决赛材料包的 `bots/comet/`。其中 `bot.json` 声明语言为 C++，`CMakeLists.txt` 登记策略头文件，`strategy.hpp` 实现赛事 `Strategy` 接口。需要材料包的 Python 3.9+、CMake 3.16+ 和支持 C++17 的编译器。Windows 使用 MinGW 时，将 `g++` 和 `mingw32-make` 加入 PATH。

在材料包根目录运行下面两条命令，可用同一张图交换出生点。这里使用随材料包提供的 `bot002`。

```powershell
python -B -m engine comet bot002 --stage finals --seed 42
python -B -m engine bot002 comet --stage finals --seed 42
```

要复现上表，另将完整决赛开发仓库放在 `bots/team097_final/`。下面从材料包根目录运行，使用仓库内与发布包同源的策略和三个基线。串行预编译，每次只跑一局。

```powershell
$seeds = Get-Content -Raw bots/team097_final/results/championship/comet-200.jsonl.seeds.json | ConvertFrom-Json
python -B bots/team097_final/tools/matches.py --pair comet anneal --pair comet neural --pair comet adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 1 --out bots/team097_final/.bench/repeat-comet.jsonl
```
