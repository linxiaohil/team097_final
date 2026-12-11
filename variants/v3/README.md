# v3 决赛版 · 领地内拦截

对手轮廓落在己方可夺领地的累计面值达到 4 时，把拦截搜索延长到 10 回合。己方没有外露轮廓且暂时拦不到时，可沿领地提前靠近 8 回合搜索范围内的敌线。

## 回合决策

策略读取 SDK 的 `turn.finals.core`，按起步加速区、持有方和剩余回合逐格推演移动。对手停机时从其出生点及实际重启倒计时估算威胁。可行路线按闭环、反夺地和存活截断的预期收益竞争，每回合重新检查下一条指令。停机期间返回当前朝向。

圈地用四邻域外部扩散，按已有领地预先划分封闭无主片。只有本次轮廓经过的旧空洞才可入账。持核闭合按新增格实际面值计算取整奖励，截线按回合初比分和对手可见线长估算赏金。普通领地上的碰撞、加速第二步撞静止对手，以及重启回合末占据敌方出生点都进入首回合安全检查。

适合对手频繁从边界伸线的对局。对手突然收线，会使为防守而走的几步失去价值。 远期路线以当前归属为准，双方同时闭合时的共有候选格、未来对手选向及提前夺走晶核都会改变实际收益。中途走过已刷新标记点会影响后续模拟，本版主要靠闭环路线顺路拾核。

## 独立包与运行

将解压出的 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放在决赛材料包的 `bots/team097_final_v3/` 下。发布包的 `strategy.hpp` 已包含本版完整策略。需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。[本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-v3.zip)

从材料包根目录运行以下两局，与本地的初赛策略 `team097_v3` 交换出生点。

```powershell
python -m engine team097_final_v3 team097_v3 --stage finals --seed 401
python -m engine team097_v3 team097_final_v3 --stage finals --seed 401
```

本版由本队初赛策略 `team097_v3` 派生，SDK 与裁判由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛源码](https://github.com/linxiaohil/team097_final/tree/6f4a212f3b6b21587438c178a73979f250de97c6/variants/v3)

## 本地实测

在决赛地图种子 401、402、403 上，每图换位并共用晶核序列。对初赛原版取得 6 胜 0 负，总分 9151 比 3168。对其余三个迁移版合计 12 胜 6 负。上述对局均打满 600 回合，本方累计响应错误为 0。每局记录包括比分、赏金、持核闭合奖励和响应时间。[迁移对照](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/migration.jsonl) · [四版循环赛](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/league.jsonl)
