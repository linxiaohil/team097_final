# adaptive_exposure 决赛版 · 主动争核、四边闭环与轮廓暴露折价

沿用 adaptive 的争核和限时收圈，加入 c12 的四边候选和 b2 的暴露时间评估。第一、二边从 3 格起按 2 格间隔搜索到 29 格，最多评估 24 个远端出发点。已暴露的轮廓受最早截断时间硬约束，新轮廓可按对手近期选择接受 4 或 8 个移动步的估计暴露，并在收益中扣除风险。

从 act 开始计时，精算、返程前缀、远端出口、随机细化分别检查 20、24、30、55 毫秒软截止。上限分别含精算 1700 条、随机细化 6500 次。达到候选上限就可提前返回。裁判的 200 毫秒另含请求往返，末段拦截和协议开销也需计入。

## 来源与验证

策略来源为初赛 v3 → 决赛 v3 → core → adaptive，结合初赛 c12、b2 的决赛迁移版。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

六张开发图上，对决赛 c12、adaptive、c12_deep 的换位整场分别为 6/6、3/6、5/6。随后冻结代码，在另一组 51 张地图上验收。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/adaptive_exposure`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/adaptive_exposure/` 目录，再将下例中本方路径换成 `adaptive_exposure`。

```powershell
python -m engine bots/team097_final/variants/adaptive_exposure bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/adaptive_exposure --stage finals --seed 486202
```
