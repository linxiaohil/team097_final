# adaptive_exposure 决赛版 · 主动争核、四边闭环与轮廓暴露折价

沿用 adaptive 的争核和限时收圈，加入 c12 的四边候选和 b2 的暴露时间评估。第一、二边从 3 格起按 2 格间隔搜索到 29 格，最多评估 24 个远端出发点。已暴露的轮廓受最早截断时间硬约束，新轮廓可按对手近期选择接受 4 或 8 个移动步的估计暴露，并在收益中扣除风险。

从 `act` 开始计时，精算、返程前缀、远端出口、随机细化分别检查 20、24、30、55 毫秒软截止。最多精算 1700 条候选、进行 6500 次随机细化。达到候选上限就可提前返回。裁判的 200 毫秒另含请求往返，末段拦截和协议开销也需计入。

## 来源与验证

策略来源为初赛 v3 → 决赛 v3 → core → adaptive，结合初赛 c12、b2 的决赛迁移版。裁判与 SDK 由赛事材料包提供。策略只使用 C++ 标准库。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛实验报告](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

六张开发图上，对决赛 c12、adaptive、c12_deep 的换位整场分别为 6/6、3/6、5/6。冻结后的 51 张预留图上，对决赛 c12、adaptive、b2 的换位胜场分别为 41/51、36/51、35/51。五组主验收 510 局，本方平均每回合往返 6.197 毫秒、最大 45.776 毫秒，双方零响应错误。对同算法低预算版的直接交手为 22/51。

## 使用

解压后将 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放到决赛材料包的 `bots/adaptive_exposure/`。发布头文件包含本版的完整实现，由材料包提供 `bot_sdk.hpp`。需要 Python 3.9+、CMake 3.16+ 和 C++17 工具链。Windows 使用 MinGW 时把 `g++` 和 `mingw32-make` 加入 PATH。[下载本版 ZIP](https://github.com/linxiaohil/team097_final/releases/download/v1.1.0/team097_final-v1.1.0.zip)

在材料包根目录对初赛 c12 换位试跑。开发仓库内的相同实现可用路径 `bots/team097_final/variants/adaptive_exposure` 启动。

```powershell
python -m engine adaptive_exposure team097_c12 --stage finals --seed 107688
python -m engine team097_c12 adaptive_exposure --stage finals --seed 107688
```
