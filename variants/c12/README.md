# c12 决赛版 · 四边闭环

在三边路线以外，向两个侧向枚举四边闭环。前两边按 3 格间隔取 3～30 格，第三边允许相对第一边偏移 −2、0 或 2 格。上一回合的剩余路线、远端出口和随机细化结果都与四边候选比较。

## 回合决策

策略读取 SDK 的 `turn.finals.core`，按起步加速区、持有方和剩余回合逐格推演移动。对手停机时从其出生点及实际重启倒计时估算威胁。可行路线按闭环、反夺地和存活截断的预期收益竞争，每回合重新检查下一条指令。停机期间返回当前朝向。

圈地用四邻域外部扩散，按已有领地预先划分封闭无主片。只有本次轮廓经过的旧空洞才可入账。持核闭合按新增格实际面值计算取整奖励，截线按回合初比分和对手可见线长估算赏金。普通领地上的碰撞、加速第二步撞静止对手，以及重启回合末占据敌方出生点都进入首回合安全检查。

适合出生点周围空间较大、能用长边圈下高面值地块的地图。狭道中长边经常无路可走，回家路上已有的轮廓也可能先被对手截断。 远期路线以当前归属为准，双方同时闭合时的共有候选格、未来对手选向及提前夺走晶核都会改变实际收益。中途走过已刷新标记点会影响后续模拟，本版主要靠闭环路线顺路拾核。

## 独立包与运行

将解压出的 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放在决赛材料包的 `bots/team097_final_c12/` 下。发布包的 `strategy.hpp` 已包含本版完整策略。需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。[本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-c12.zip)

从材料包根目录运行以下两局，与本地的初赛策略 `team097_c12` 交换出生点。

```powershell
python -m engine team097_final_c12 team097_c12 --stage finals --seed 401
python -m engine team097_c12 team097_final_c12 --stage finals --seed 401
```

本版由本队初赛策略 `team097_c12` 派生，SDK 与裁判由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛源码](https://github.com/linxiaohil/team097_final/tree/6f4a212f3b6b21587438c178a73979f250de97c6/variants/c12)

## 本地实测

在决赛地图种子 401、402、403 上，每图换位并共用晶核序列。对初赛原版取得 6 胜 0 负，总分 8169 比 3031。对其余三个迁移版合计 7 胜 11 负。上述对局均打满 600 回合，本方累计响应错误为 0。每局记录包括比分、赏金、持核闭合奖励和响应时间。[迁移对照](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/migration.jsonl) · [四版循环赛](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/league.jsonl)
