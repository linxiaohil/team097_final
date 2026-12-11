# adaptive_deep 决赛版 · adaptive 扩展闭环搜索

在 adaptive 的争核和限时收圈上加入 c12 的四边闭环，前两边按 2 格步长取样。扩大到 24 个远端出发点，最多精算 1700 条和随机细化 6500 次。四阶段分别在 20、24、30、55 毫秒附近结束。新轮廓仍使用硬安全阈值。

争核、四边搜索和严格的切线限制会争用同一回合的计算时间，也可能放弃可以安全走完的窄路。

## 来源与验证

策略来源为初赛 v3 → 决赛 v3 → core → adaptive，加入初赛 c12 迁移版的闭环搜索。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

在六张开发图上，对现役 adaptive 单局 7/12、换位整场 4/6。对决赛 c12 单局 7/12、换位整场 3/6。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/adaptive_deep`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/adaptive_deep/` 目录，再将下例中本方路径换成 `adaptive_deep`。

```powershell
python -m engine bots/team097_final/variants/adaptive_deep bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/adaptive_deep --stage finals --seed 486202
```
