# meridian 决赛实验版

从决赛 comet 派生。策略血缘经过 relay、expedition 和 anneal，可追溯到初赛参赛版 c12 的四边闭环、v3 的主动拦截和 b2 的暴露估价。[初赛仓库](https://github.com/linxiaohil/team097)

## 决策

沿用 comet 的两段晶核路线搜索。拾取前最多规划 26 回合，拾取后按加速移动继续规划最多 13 回合的返程。路线逐步检查缺陷、轮廓、自交和对手到达时间，并按安全返回后剩余的持核时间估价。

决赛终分为领土面值加永久奖励。持核闭合按实际新占格原始面值获得向下取整的 30% 奖励，被对手截断长轮廓则可能送出赏金，并损失后续持核收益。meridian 把预计赏金与失去的持核时间纳入闭合风险估价，应用在起圈、继续已规划路线、退火搜索和常规闭合。持核且轮廓受威胁，或领先且较长的轮廓受威胁时，优先搜索符合原安全约束的提前闭合路线。

规划以对手到达时间估计暴露风险。对手临时改变路线或抢先闭合时，实际净领土分及持核收益可能变化。

## 50 图验收

验收使用此前为 meridian 冻结的 200 图清单中的前 50 个种子。每个对手在同一地图和同一晶核种子上交换两个座位，共 100 局。每三个种子按升序组成一场六局制，余下两图仍计入单局和换位地图成绩。验收共 300 局，均打满 600 回合。双方无响应错误，meridian 的最高单回合请求往返耗时为 50.501 毫秒，裁判时限为 200 毫秒。

| 对手 | 单局 | 换位地图 | 六局制 |
| --- | ---: | ---: | ---: |
| anneal | 80/100（80%） | 40/50（80%） | 15/16 |
| neural | 78/100（78%） | 42/50（84%） | 15/16 |
| adaptive_exposure | 87/100（87%） | 47/50（94%） | 16/16 |

只有对 adaptive_exposure 的单局及换位地图胜率均严格超过 80%。在同批种子上的四强循环中，meridian 以六局制 46/48 排名第一。测试地图来自材料包的随机生成器，实际手绘地图上的表现仍待验证。[四强循环榜](https://github.com/linxiaohil/team097_final/blob/48f8967/RANKINGS.md)

[冻结种子](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/meridian-50.jsonl.seeds.json) · [逐局记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/meridian-50.jsonl) · [迭代记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/README.md) · [冻结源码](https://github.com/linxiaohil/team097_final/tree/6b1118f/meridian)

## 安装和本地对战

将发布包中的 `bot.json`、`CMakeLists.txt`、`strategy.hpp`、`README.md` 解压到决赛材料包的 `bots/meridian/`，保留 `bot.json` 的 `{"language":"cpp"}`。需要官方决赛 SDK、Python 3.9+、CMake 3.16+ 和 C++17 编译器，无外部模型或权重文件。Windows 使用 MinGW 时，将 `g++` 与 `mingw32-make` 加入 PATH。

从材料包根目录运行。以下示例假设对手也解压到 `bots/adaptive_exposure/`，两条命令用同一地图种子依次交换出生点。

```powershell
python -B -m engine meridian adaptive_exposure --stage finals --seed 4791201
python -B -m engine adaptive_exposure meridian --stage finals --seed 4791201
```

用发布版基线复现 50 图成绩时，将完整决赛仓库置于材料包的 `bots/team097_final/`，再从材料包根目录运行以下命令。批量脚本会为每个种子打两个座位，晶核种子与地图种子相同，按顺序完成预编译和对战。

```powershell
$repo = 'bots/team097_final'
$seeds = Get-Content -Raw "$repo/results/championship/meridian-50.jsonl.seeds.json" | ConvertFrom-Json
python -B "$repo/tools/matches.py" --pair meridian anneal --pair meridian neural --pair meridian adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 1 --out "$repo/.bench/repeat-meridian-50.jsonl"
```
