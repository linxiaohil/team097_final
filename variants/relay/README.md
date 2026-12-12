# relay 决赛策略

本包是经过完整对战验收的实验候选。使用 C++17 启发式搜索，运行时只依赖赛事 SDK，无需下载权重或安装神经网络框架。它属于初赛 c12、v3、b2 的决赛闭环搜索谱系，经 adaptive_exposure、anneal 和 expedition 演进而来。[冻结源码](https://github.com/linxiaohil/team097_final/tree/18c0fb9/relay)

## 决策方法

从 expedition 派生。规划器会估计沿途拾取晶核后，在本次闭合之后还剩多少可用回合，再按对手最早到达标记的时间折价。这个估值让规划器可以选择既能闭合又能顺路取核的路线。已在手里的晶核只按后续移动和实际闭合计价；第 600 回合以后的持有时间没有收益。

普通格和关键格分别值 1 和 3 分，夺取敌地时会同时减少对手的领土分。持核闭合还会将新占面值的 30% 向下取整，计入永久奖励。策略逐回合比较圈地、争核和截断对手轮廓的收益；截断方必须在该回合存活才能取得赏金。

## 对战验证

下表来自 51 张随机决赛地图，每张图交换座位、使用相同晶核种子。换位地图按两局整场规则计胜，六局制按种子升序每三图结算一场。对三个基线的换位地图胜率均超过 80%，单局胜率仅对 adaptive_exposure 超过 80%。竞争晶核时，对手的实际动作可能与最早抵达估计有差异。

| 对手 | 单局胜场 | 换位地图胜场 | 六局制胜场 |
| --- | ---: | ---: | ---: |
| anneal | 78/102（76.5%） | 42/51（82.4%） | 17/17 |
| neural | 75/102（73.5%） | 42/51（82.4%） | 14/17 |
| adaptive_exposure | 83/102（81.4%） | 45/51（88.2%） | 17/17 |

[逐局记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/validation-2.jsonl) · [验收与迭代说明](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/README.md)

## 解压与运行

把 ZIP 根目录的四个文件解压到决赛材料包的 `bots/relay/`。其中 `bot.json` 声明语言为 C++，`CMakeLists.txt` 登记策略头文件，`strategy.hpp` 实现赛事 `Strategy` 接口。需要材料包的 Python 3.9+、CMake 3.16+ 和支持 C++17 的编译器。Windows 使用 MinGW 时，将 `g++` 和 `mingw32-make` 加入 PATH。

在材料包根目录运行下面两条命令，可用同一张图交换出生点。这里使用随材料包提供的 `bot002`。

```powershell
python -B -m engine relay bot002 --stage finals --seed 42
python -B -m engine bot002 relay --stage finals --seed 42
```

要复现上表，另将完整决赛开发仓库放在 `bots/team097_final/`。下面从材料包根目录运行，使用仓库内与发布包同源的策略和三个基线。串行预编译，每次只跑一局。

```powershell
$seeds = (python -c "from random import Random; print(*Random(73221690).sample(range(81000000,90000000),51))").Split(' ')
python -B bots/team097_final/tools/matches.py --pair relay anneal --pair relay neural --pair relay adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 1 --out bots/team097_final/.bench/repeat-relay.jsonl
```
