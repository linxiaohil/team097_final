# 合流二版（confluence_v2）

这是决赛用 C++17 策略，直接派生自合流一版（confluence）。一版与六强榜前三名在 40 张地图上交换座位，对 relay 赢 41/80 局，对 meridian 赢 36/80 局，对 comet 赢 35/80 局。对 comet 的 45 场负局中，终局领土面值平均落后约 921 分、持核闭合奖励落后约 235 分，平均少闭合 3.6 次。这些统计描述败局的特点。二版检验增加普通围地搜索能否改善实际得分和胜率。[一版策略和成绩](https://github.com/linxiaohil/team097_final/tree/master/variants/confluence)

## 决策与改动

策略先枚举闭合路线，再按实际子步模拟加速、墙、自交、可截断时间和回家时圈住的区域。估价考虑领土面值、高面值区、抢占对手领土和持核闭合奖金。策略将圈地收益与转移起圈点、争核和截断收益直接比较，每回合根据真实状态重新核查原计划。争核采用加速返程搜索；持核或领先时会评估遭截断可能损失的赏金，轮廓受威胁时尝试提前回家。

二版只调整普通闭环搜索的预算。三项取值参照 relay，退火仍每 1,100 次从当前最佳路线重新开始。预算从进入本回合的 `act()` 开始，用 `std::chrono::steady_clock` 计时。每次进入下一次迭代前同时检查次数和时间。

| 搜索阶段 | 一版次数上限 | 二版次数上限 | 二版累计时间软截止 |
| --- | ---: | ---: | ---: |
| 对包围盒粗排入围的闭环精算实际收益 | 520 | 1,550 | 15 ms |
| 随机生成路线或微调已有路线 | 1,000 | 3,800 | 30 ms |
| 模拟退火改进路线 | 2,200 | 7,400 | 58 ms |

实际搜索量由机器负载、地图和当回合局势决定。58 ms 是退火阶段的软截止。之后仍需完成争核、截断等决策，官方 200 ms 限额按完整回合响应衡量。更深的搜索也可能增加平分时的耗时劣势。

## 使用

将本目录的 `strategy.hpp`、`bot.json`、`CMakeLists.txt`、`README.md` 放入官方决赛材料包的 `bots/confluence_v2/`。使用材料包的 Python、CMake 和 C++17 编译器。同样安装 relay 到 `bots/relay/` 后，可从材料包根目录用一个种子交换先后手。

```powershell
python -B -m engine confluence_v2 relay --stage finals --seed 342776587
python -B -m engine relay confluence_v2 --stage finals --seed 342776587
```

在决赛策略仓库根目录运行以下命令，可复用一版相同的 40 个地图种子，逐图交换座位，与三名对手各打 80 局。编译、运行并发均为 1。

```powershell
$seeds = Get-Content -Raw results/fusion/confluence-40.jsonl.seeds.json | ConvertFrom-Json
python -B tools/matches.py --pair confluence_v2 relay --pair confluence_v2 meridian --pair confluence_v2 comet --seeds $seeds --build-jobs 1 --jobs 1 --out .bench/repeat-confluence-v2-40.jsonl --resume
```

## 40 图实测

构建 `f2be2e9804f0af9a` 在与一版相同的 40 张地图上完成 240 局。每组三图六局，按种子升序组成 13 场，剩余一图计入单局和换位结果。

| 对手 | 单局胜场 | 胜率 | 换位胜图 | 六局制胜场 |
| --- | ---: | ---: | ---: | ---: |
| relay | 45/80 | 56.25% | 27/40 | 7/13 |
| meridian | 39/80 | 48.75% | 18/40 | 5/13 |
| comet | 44/80 | 55.00% | 24/40 | 7/13 |

合计 128/240，比一版多赢 16 局。对 comet 的单局净分从 −15,150 提至 +6,900，对 meridian 的六局制仍少赢一场。每组平均响应 9.87 至 9.93 ms，完整赛程的最高响应 41.488 ms，双方零错误。迭代使用的 40 张随机图是开发样本，手绘决赛图上的胜率仍待验证。[逐局结果和版本对照](https://github.com/linxiaohil/team097_final/tree/main/results/fusion)
