# adaptive_exposure_fast 决赛版 · 同算法低预算对照

主动争核、限时收圈、四边路线取样、24 个远端出发点以及轮廓暴露折价均与 adaptive_exposure 相同。精算、返程前缀、远端出口、随机细化改在 6、10、12、18 毫秒附近截止，精算与随机细化分别上限 1000 条与 1350 次。

回合时钟和迭代次数都会改变最终评估到的候选。保留了完整策略集合，因此即使很快完成搜索，选择也可能与早期的 adaptive 不同。

## 来源与验证

本版从决赛 adaptive 派生，吸收初赛 c12、b2 迁移版的闭环与风险判断。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

本版与高预算版直接交手，换位对决 29 胜 22 负，六局整场 9 胜 8 负。对决赛 c12、adaptive 和 b2 的换位胜场分别为 33/51、32/51 和 32/51。上述三个对手的 306 局中，本方平均每回合往返 3.832 毫秒、最大 33.673 毫秒，双方零响应错误。

## 使用

解压后将 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放到决赛材料包的 `bots/adaptive_exposure_fast/`。发布头文件包含本版的完整实现，由材料包提供 `bot_sdk.hpp`。需要 Python 3.9+、CMake 3.16+ 和 C++17 工具链。Windows 使用 MinGW 时把 `g++` 和 `mingw32-make` 加入 PATH。[下载本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-adaptive_exposure_fast.zip)

在材料包根目录对初赛 c12 换位试跑。开发仓库内的相同实现可用路径 `bots/team097_final/variants/adaptive_exposure_fast` 启动。

```powershell
python -m engine adaptive_exposure_fast team097_c12 --stage finals --seed 107688
python -m engine team097_c12 adaptive_exposure_fast --stage finals --seed 107688
```
