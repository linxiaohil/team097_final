# equinox 决赛实验版

从决赛 meridian 派生，继承 comet 的两段式争核、闭合风险估价与跨回合路径规划。经 relay、expedition 和 anneal 可追溯到初赛参赛版 c12 的四边闭环、v3 的主动拦截和 b2 的暴露估价。[初赛仓库](https://github.com/linxiaohil/team097)

## 决策

在 1 号座位将公开地图与每回合局面旋转 180°，同时交换双方编号，让两个座位都以 0 号座位、开局朝上的视角进入同一个规划器。规划器返回指令后，再将方向转回裁判坐标。此改动针对搜索方向和遍历顺序造成的座位差。

变换覆盖地形、校准区、加速区及标记、领地、轮廓、双方状态和计分，以及晶核坐标与持有方。加速区仍按裁判给出的顺序排列，区号与对应的旋转后坐标一致。事件字符串保留裁判原文，规划器的决策未读取该字段。

继承 meridian 对截线赏金和持核时间的估价。持核轮廓或领先时的较长轮廓受到威胁，规划器会在现有安全约束下尝试提早闭合。统一坐标仍保留地图地形和出生位的实际差异，对手行为也会影响提前闭合的收益。

## 50 图验收

验收使用赛前另行冻结的 50 个随机地图种子。每个对手在同一地图和同一晶核种子上交换两个座位，共 100 局。每三个种子按升序组成一场六局制，余下两图仍计入单局和换位地图成绩。验收共 300 局，均打满 600 回合，双方无响应错误。

| 对手 | 单局 | 换位地图 | 六局制 |
| --- | ---: | ---: | ---: |
| anneal | 80/100（80%） | 45/50（90%） | 16/16 |
| neural | 69/100（69%） | 39/50（78%） | 14/16 |
| adaptive_exposure | 76/100（76%） | 43/50（86%） | 14/16 |

这批地图中最弱对阵为 neural，三组对阵的单局胜率均未严格超过 80%。meridian 与 equinox 使用不同批次的随机图，成绩差包含抽样波动。[验收和排名](https://github.com/linxiaohil/team097_final/blob/48f8967/RANKINGS.md)

[冻结种子](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/equinox-50.jsonl.seeds.json) · [逐局记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/equinox-50.jsonl) · [迭代记录](https://github.com/linxiaohil/team097_final/blob/48f8967/results/championship/README.md) · [冻结源码](https://github.com/linxiaohil/team097_final/tree/456514e/equinox)

## 安装和本地对战

将发布包中的 `bot.json`、`CMakeLists.txt`、`strategy.hpp`、`README.md` 解压到决赛材料包的 `bots/equinox/`，保留 `bot.json` 的 `{"language":"cpp"}`。需要官方决赛 SDK、Python 3.9+、CMake 3.16+ 和 C++17 编译器，无外部模型或权重文件。Windows 使用 MinGW 时，将 `g++` 与 `mingw32-make` 加入 PATH。

从材料包根目录运行。以下示例假设对手也解压到 `bots/adaptive_exposure/`，两条命令用同一地图种子依次交换出生点。

```powershell
python -B -m engine equinox adaptive_exposure --stage finals --seed 4791201
python -B -m engine adaptive_exposure equinox --stage finals --seed 4791201
```

用发布版基线复现 50 图成绩时，将完整决赛仓库置于材料包的 `bots/team097_final/`，再从材料包根目录运行以下命令。批量脚本会为每个种子打两个座位，晶核种子与地图种子相同，按顺序完成预编译和对战。

```powershell
$repo = 'bots/team097_final'
$seeds = Get-Content -Raw "$repo/results/championship/equinox-50.jsonl.seeds.json" | ConvertFrom-Json
python -B "$repo/tools/matches.py" --pair equinox anneal --pair equinox neural --pair equinox adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 1 --out "$repo/.bench/repeat-equinox-50.jsonl"
```
