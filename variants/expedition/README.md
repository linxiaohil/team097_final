# expedition · 决赛 v1.3.0

从决赛 v1.2.0 的 anneal 派生，继承闭环和截断规划。初赛来源包括参赛版 c12 的四边闭环、v3 的主动拦截和 b2 的暴露估价。[初赛仓库](https://github.com/linxiaohil/team097)

## 决策

决赛终分由领土面值与永久奖励相加。夺取敌方普通格时分差增加 2，夺取敌方关键格时增加 6。加速移动分别模拟中间格和落点。闭合按四邻扩散估算范围，己方图形区和轮廓阻挡扩散。对方校准格和缺陷不可划入，已经围住的无主连通片需要轮廓实际触及。持核闭合按实际新占格原始面值获得向下取整的 30% 永久奖励。截线规划也考虑存活赏金和晶核转移。

初次布局时通过四邻最短路计算各格到晶核刷新标记以及双方出生点的距离。开局优先评估临近标记和双方争夺区域的闭环，逐步下调这些区域的额外权重。夺取对手领土按双方的净分差加权，并计入当前前线与最近丢失领地。终局估价回归裁判净分差，持核奖励按永久得分估价。无核闭环的固定移动成本从 38 调为 25，缩短完成闭环的周期。退火搜索软截止为 58 毫秒。

本版继承 territory_prime 的争核公告机制与最多 27 回合的分层路线搜索。起圈、争核和领地前线搜索均保存逐回合指令。起圈另存选中的闭合路径，到达出发格后重新计算该闭合的收益。每回合用最新的己方领地、轮廓、对手最早到达时间与晶核状态复核。路线可行时，续行在收益比较获得 16% 的偏好，以减少同一片领地里的反复折返。近期到访过的出发位置降低优先级。

对手远期行为以最早到达时间估计。对方提前回收轮廓或双方同一步闭合时，实际收益可能与规划值不同。搜索同时受墙钟截止和迭代上限影响，硬件负载也会影响评估过的路线数。

## 独立验收

六图四强循环排名第一，六局制 4/6，换位地图 12/18，单局 21/36，正常局净分 +12,136。另在 51 张预留地图上对三个基线各换位 102 局，总计 306 局。以下为 expedition 的成绩。

| 对手 | 单局 | 换位地图 | 六局制 |
| --- | ---: | ---: | ---: |
| anneal | 83/102（81.4%） | 48/51（94.1%） | 17/17 |
| neural | 72/102（70.6%） | 42/51（82.4%） | 16/17 |
| adaptive_exposure | 74/102（72.5%） | 39/51（76.5%） | 16/17 |

仅对 anneal 同时达到单局和换位地图的 80% 门槛。独立验收中本方零响应错误，最高单回合往返耗时 78.234 毫秒。预留地图来自材料包随机生成器。[排名及区间](https://github.com/linxiaohil/team097_final/blob/master/RANKINGS.md) · [迭代及逐局记录](https://github.com/linxiaohil/team097_final/tree/master/results/championship)

## 构建和复现

将四文件放进决赛材料包的 `bots/expedition`。需要 Python 3.9+、CMake 3.16+、C++17 编译器及材料包自带 SDK。Windows 使用 MinGW 时需将 `g++` 和 `mingw32-make` 加入 PATH。下列命令从材料包根目录运行，并假设决赛完整开发仓库位于 `bots/team097_final`。

```powershell
$seeds = (python -c "import random; print(*random.Random(34211127).sample(range(30000000,67000000),51))").Split(' ')
python -B bots/team097_final/tools/matches.py --pair expedition anneal --pair expedition neural --pair expedition adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 5 --out bots/team097_final/.bench/expedition-repeat.jsonl
```
