# c12_deep 决赛版 · c12 扩展闭环搜索

沿用决赛 c12 的安全阈值与截线评估。四边候选前两边从 3 起按 2 格间隔取到 29。在最多 24 个起点上评估走到边界和收圈的总时间。精算上限为 1700 条，随机细化最多 6500 次。精算、补齐返程、远端出发点、随机细化的截止分别为 20、24、30、55 毫秒。

新路线仍要在对手理论上有机会切线前闭合，这可能放弃对手实际上不会截断的高价值路线。

## 来源与验证

策略来源为初赛 c12 → 决赛 c12。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

每个对手六张开发图，换位整场对决赛 c12 为 4/6，对 adaptive 为 4/6。单局分别为 6/12 和 5/12。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/c12_deep`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/c12_deep/` 目录，再将下例中本方路径换成 `c12_deep`。

```powershell
python -m engine bots/team097_final/variants/c12_deep bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/c12_deep --stage finals --seed 486202
```
