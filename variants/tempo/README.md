# tempo 决赛版 · 短周期闭环

沿用 v3 的拦截和反夺地，在所有回合将闭环收益率分母中的固定成本从 38 降为 16。相同面值的候选中，更早回家的路线更容易被选中。

## 决策依据

估值包含走到领地远端出口的时间，三边搜索、随机细化和续走上一回合路线使用同一个固定成本。普通格与关键图形格分别按 1 分和 3 分计值，夺取敌方领地另有战术权重。移动中经过晶核的路线会推演拾核后从下一回合开始的两步移动。

闭环估值用两次四邻域外部扩散，剔除缺陷、对手校准区和本轮没有落笔的旧无主空洞。持核额外奖励按实际新增面值乘 30% 后取整。切线按回合初的分差估算普通或逆风赏金，首回合枚举对手三个合法朝向，检查第一步、第二步碰撞和安全重启占格。策略执行第一条指令，下回合从裁判快照重新决策。

密集短圈能及早兑现得分，却可能给对手腾出大片高价值空间。与更愿意承担轮廓暴露风险的 b2 直接交手，短闭环的优势不稳定。

## 独立包与运行

将解压出的 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放在决赛材料包的 `bots/team097_final_tempo/` 下。发布包的 `strategy.hpp` 已包含本版完整策略。需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。[本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-tempo.zip)

从材料包根目录运行以下两局，与本地的初赛策略 `team097_c12` 交换出生点。

```powershell
python -m engine team097_final_tempo team097_c12 --stage finals --seed 510
python -m engine team097_c12 team097_final_tempo --stage finals --seed 510
```

本版由本队决赛策略 `v3` 派生，SDK 与裁判由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛源码](https://github.com/linxiaohil/team097_final/tree/6f4a212f3b6b21587438c178a73979f250de97c6/variants/tempo)

## 对战记录

在调参图 510、511、512 上，对 v3 为 5 胜 1 负，对 b2 和 core 均为 3 胜 3 负，两组分别以总分少 1231 和 1848 分告负。 每张图的两局共用晶核位置序列。[调参局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/tuning.jsonl) · [定版局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/refinement.jsonl) · [验收与复现方法](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/README.md)
