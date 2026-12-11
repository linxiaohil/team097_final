# c12_clock 决赛版 · c12 截止时间对照

从决赛 c12 直接派生，保留原来的三边、四边、远端出口和随机路线候选。把精算截止从 6 调至 20 毫秒，随机细化截止从 18 调至 55 毫秒。精算上限仍是 1000 条，随机上限仍是 1350 次。

这个对照测量时间上限本身的效果。若原搜索先达到次数上限，延长时间未必能增加搜索量。

## 来源与验证

策略来源为初赛 c12 → 决赛 c12。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

对决赛 c12 的六个同图换位对决全部打成 1∶1，总分和领先回合也分别相同。双方各赢三张图，六张图均由累计耗时决胜。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/c12_clock`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/c12_clock/` 目录，再将下例中本方路径换成 `c12_clock`。

```powershell
python -m engine bots/team097_final/variants/c12_clock bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/c12_clock --stage finals --seed 486202
```
