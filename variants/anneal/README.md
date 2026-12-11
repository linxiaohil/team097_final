# anneal 决赛版

本版在 v1.1.0 `adaptive_exposure` 上增加模拟退火搜索。基线先评估四边闭环、远端出发点和普通随机候选。退火以其中最好的闭环为起点，调整边长、尝试翻转边的方向、重算返程，或采样新的三至六边轮廓。

闭环通过同一套首步合法性和截线风险检查后，以风险折算的每回合预计收益评分。搜索按 `exp((新收益 - 当前收益) / 温度)` 的概率接受降分路线，另外保留全程收益最高的可行路线。每 2400 次尝试用当前最优路线重新启动，初始温度为该路线收益（最低按 1.0 计算）的 14%，每次尝试乘以 0.9986。退火最多尝试 12000 次，从 `act` 起算的软截止为 90 毫秒。后续仍与争核、截线和收圈逻辑一起决定最终命令。正式裁判的 200 毫秒包含 SDK 和 HTTP 往返。

## 来源与使用

初赛来源包括 v3、c12 和 b2，决赛迁移后经 adaptive 和 adaptive_exposure 形成基线。[初赛仓库](https://github.com/linxiaohil/team097) · [基线实验](https://github.com/linxiaohil/team097_final/tree/master/results/search-budget)

本版使用赛事材料包所附的 SDK。开发目录可直接用材料包执行，发布时导出 `bot.json`、`CMakeLists.txt`、`README.md`、`strategy.hpp` 四个文件，发布头文件包含完整实现。需求为 Python 3.9+、CMake 3.16+、C++17。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。

已经解压独立提交包时，将四个文件置于材料包的 `bots/anneal/`，并用 `anneal` 替换下面的开发目录路径。在决赛材料包根目录运行以下两局，地图与晶核种子相同，交换双方出生点。

```powershell
python -m engine bots/team097_final/variants/anneal bots/team097_final/variants/adaptive_exposure --stage finals --seed 107688
python -m engine bots/team097_final/variants/adaptive_exposure bots/team097_final/variants/anneal --stage finals --seed 107688
```

## 验收

退火在 51 张验收图上分别赢下对 v1.1.0、决赛 c12、决赛 b2 的 31、37、36 场换位对决，三图六局制分别是 11/17、13/17、16/17。306 局的平均请求往返约 14.74 毫秒，最大 69.647 毫秒，零响应错误。消融中，对同为 90 毫秒软截止的随机搜索赢 30/51 张图，六局制赢 8/17 场，双方实际耗时也有差异。完整赛程、赏金数据和复现命令见决赛开发仓库。[决赛实验](https://github.com/linxiaohil/team097_final/tree/master/results/finals-methods)
