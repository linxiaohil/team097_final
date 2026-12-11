# c12_exposure 决赛版 · c12 扩展搜索与暴露折价

在 c12_deep 的路线集合上加入 b2 的轮廓暴露时间估计。现有轮廓仍按敌方最早到达时间做硬过滤。新轮廓记录落笔移动步，按对手近期截线倾向对短暂暴露折价。四阶段 20、24、30、55 毫秒，最终随机迭代最多 6500 次。

可接受的暴露取决于对手以往的截线选择，对手临场改变走法会使风险估计失准。

## 来源与验证

策略来源为初赛 c12 → 决赛 c12，结合初赛 b2 的决赛迁移版。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

六张开发图上，对决赛 c12 单局 5/12、换位整场 2/6。对 adaptive 单局 7/12、换位整场 4/6。

## 使用

需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。开发仓库中的本版位于 `variants/c12_exposure`，与 `src/planner.hpp` 一同构建。用四文件独立包时，将包中的文件放在材料包的 `bots/c12_exposure/` 目录，再将下例中本方路径换成 `c12_exposure`。

```powershell
python -m engine bots/team097_final/variants/c12_exposure bots/team097_final/variants/c12 --stage finals --seed 486202
python -m engine bots/team097_final/variants/c12 bots/team097_final/variants/c12_exposure --stage finals --seed 486202
```
