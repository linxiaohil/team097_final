# adaptive_exposure_fast 决赛版 · 同算法低预算对照

主动争核、限时收圈、四边路线取样、24 个远端出发点以及轮廓暴露折价均与 adaptive_exposure 相同。精算、返程前缀、远端出口、随机细化改在 6、10、12、18 毫秒附近截止，精算与随机细化分别上限 1000 条与 1350 次。

回合时钟和迭代次数都会改变最终评估到的候选。保留了完整策略集合，因此即使很快完成搜索，选择也可能与早期的 adaptive 不同。

## 来源与验证

策略来源为与 adaptive_exposure 同源，包含决赛 adaptive、c12、b2 的策略。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

本版与冻结候选在相同的 51 张验收地图上直接换位对战，用于测量搜索预算的影响。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/adaptive_exposure_fast`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/adaptive_exposure_fast/` 目录，再将下例中本方路径换成 `adaptive_exposure_fast`。

```powershell
python -m engine bots/team097_final/variants/adaptive_exposure_fast bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/adaptive_exposure_fast --stage finals --seed 486202
```
