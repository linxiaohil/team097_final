# 合流三版（confluence_v3）

三版从决赛合流二版派生。二版在 112 场单局败局里平均拾核 1.71 次，对手为 3.64 次。决赛规定，成功截断持核者且本回合存活的一方获得剩余持核时间，同时按受害方轮廓长度和回合开始前的分差结算赏金。三版检验加强这一种截断机会能否改善实际成绩。

## 决策

普通路线沿用二版的闭合候选精算、局部搜索和模拟退火，计算加速后的子步、围地面值和持核闭合的 30% 永久奖励。规划器把这些路线与争核返程、抢占起圈位置、截断、提前回家放在一起比较。每回合重新检查下一步能否存活。

当对手持核时，若常规搜索只看一至四回合，允许搜索到最多六回合内的截断，同时受对方最早收圈和己方轮廓安全时限约束。估算易主可用回合数时取剩余持核时长与比赛剩余回合的较小值，扣掉到达时间并截断到零。每个可用回合按 5.8 计价，沿用二版对顺路拾核的估值尺度，这个权重是搜索启发值。实际得分由围地、闭合奖金和赏金产生。处于劣势时赏金翻倍，比较候选时仍要考虑追击耗时和放弃圈地的收益。

## 使用与复现

将本目录的四个文件放入决赛材料包的 `bots/confluence_v3/`，并将 relay 安装到 `bots/relay/`。需要材料包的 Python、CMake 和 C++17 工具链。在材料包根目录可运行一张图的换位赛。

```powershell
python -B -m engine confluence_v3 relay --stage finals --seed 342776587
python -B -m engine relay confluence_v3 --stage finals --seed 342776587
```

在决赛仓库根目录运行下列命令，复用与一版、二版相同的 40 图。三名对手各打双座位 80 局，共 240 局。

```powershell
$seeds = Get-Content -Raw results/fusion/confluence-40.jsonl.seeds.json | ConvertFrom-Json
python -B tools/matches.py --pair confluence_v3 relay --pair confluence_v3 meridian --pair confluence_v3 comet --seeds $seeds --jobs 1 --build-jobs 1 --resume --out .bench/repeat-confluence-v3.jsonl
```

本轮使用开发地图，追击期间对手可能提前收圈或改变方向，实际易主机会与启发值之间的差异须由换位赛检验。

## 40 图实测

构建 `cccf11482910a943` 共赢 129/240 局（53.75%）。对 relay 赢 45/80 局、27/40 张换位图、7/13 场六局制。对 meridian 为 39/80、18/40、5/13，对 comet 为 45/80、25/40、7/13。与二版相同地图、相同座位相比，只在种子 447664807 对 comet 的 1 号位翻盘。240 局双方零错误，本策略回合响应平均 9.967 ms，最高 50.041 ms。三版作为实验候选发布。[逐局记录及迭代分析](https://github.com/linxiaohil/team097_final/tree/main/results/fusion)
