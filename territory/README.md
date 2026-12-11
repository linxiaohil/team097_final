# territory 决赛实验策略

从决赛 v1.2.0 的 anneal 派生，继承闭环/截断规划及初赛 v3、c12、b2 的对应实现。使用 C++17 和赛事决赛 SDK，可在材料包内独立构建。

初次布局时通过四邻最短路计算各格到晶核刷新标记以及双方出生点的距离。开局优先评估临近标记和双方争夺区域的闭环，逐步下调这些区域的额外权重。夺取对手领土按双方的净分差加权，并计入当前前线与最近丢失领地。终局估价回归裁判净分差，持核奖励按永久得分估价。无核闭环的固定移动成本从 38 调为 25，缩短完成闭环的周期。退火搜索软截止为 58 毫秒。

从材料包根目录以版本所在目录作为赛题 SDK 的 bot 参数。以下命令使用同一地图和晶核种子，交换出生点各打一局。

```powershell
python -B bots/team097_final/tools/matches.py --pair team097_final/.bench/candidates/territory anneal --seeds 192811 --build-jobs 1 --jobs 5 --out bots/team097_final/.bench/territory-smoke.jsonl
```

这是开发候选，具体胜率和响应耗时以对应对战记录为准。
