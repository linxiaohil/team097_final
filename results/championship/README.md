# 争取三个基线各超过 80% 的迭代记录

基线是决赛发布版 anneal、neural、adaptive_exposure。三者的构建摘要分别以 `779bebf3`、`f68d40b0`、`feb37389` 开头。每张地图用相同晶核序列打两个座位，均走 600 回合、200 毫秒时限的材料包 HTTP 裁判。逐个预编译之后再开局，整个测试最多并行五局。[四强循环和验收表](../../RANKINGS.md)

## 选择依据

决赛把领土面值与永久奖励相加。把已占格从对手手里夺过来，普通格使双方分差改变 2，关键格改变 6。持有晶核时，闭合按新占格的原始面值获得 30% 永久奖励。截断对手而本方存活时才能取得赏金。单局结束先比终局分，换位两局打成 1∶1 时先比两局总分。因此我们同时统计单局与换位胜场，区分局部战术收益和整局领土净值。

前三轮统一使用 4791201～4791204 四张开发图。下表数字为对每个基线的单局胜数，每格满分 8。三份原始文件保留了每局双方的构建、事件、奖励、计时与错误。[第一轮](screen1.jsonl) · [第二轮](screen2.jsonl) · [第三轮](screen3.jsonl)

| 候选 | 核心改动 | anneal | neural | adaptive_exposure |
| --- | --- | ---: | ---: | ---: |
| territory | 按终局净分估价领土，开局争夺晶核控制区，缩短无核闭合周期 | 6 | 8 | 7 |
| counter | 对手方向赋权并联合推演两个移动步，估算截线与易主收益 | 4 | 4 | 5 |
| territory_route | 保留领土估价，对短路径前缀追加绕障返程搜索 | 6 | 8 | 7 |
| counter-v2 | 按对手首步分别搜索九回合威胁 | 5 | 4 | 5 |
| stride | 对手向己方轮廓靠近时收圈，其余局面允许更长暴露 | 3 | 3 | 4 |
| sweep | 在 stride 基础上进一步放宽远期风险约束 | 3 | 2 | 2 |
| territory_prime | 提前最多 27 回合规划晶核预告区的抵达与拾取 | 6 | 6 | 6 |
| pressure | 推进到敌方校准区，在己方领地跟踪对手轮廓 | 2 | 2 | 2 |
| citadel | 大幅提高晶核及对手校准区附近的土地估值 | 5 | 5 | 6 |
| dominion | 进一步提高前线位置权重 | 1 | 4 | 4 |

territory 与 territory_route 都赢了 21/24 单局，分别赢下 12/12 和 10/12 个换位对决。把截断或施压当作主要目标的候选落后。扩大远期暴露窗口同样降低了单局胜率。这些是四图筛选结果，不能单独归因于某个参数。

## 复赛和独立验收

复赛采用 `random.Random(196443).sample(range(9900000,18000000),8)` 抽取的另一批地图。前两名与两个新候选同场比较。harvest_fix 估算争核绕行、持核闭环的后续机会以及终局真实净分。其初版 harvest 的局部变量和模板参数重名，在开赛前已将其改名并另存快照。expedition 保存远程出发点、争核和前线路线，每回合重查安全性与局势，目标是减少领地内折返。

| 复赛候选 | anneal 单局 | neural 单局 | adaptive_exposure 单局 |
| --- | ---: | ---: | ---: |
| expedition | 14/16 | 12/16 | 12/16 |
| harvest_fix | 12/16 | 11/16 | 12/16 |
| territory | 11/16 | 10/16 | 9/16 |
| territory_route | 11/16 | 10/16 | 7/16 |

expedition 的最弱对阵为 12/16，赢得复赛。冻结后的六图循环中，expedition 获得六局制 4/6、换位地图 12/18、单局 21/36 和净分 +12,136，按六局胜场排名第一。[复赛逐局](semifinal.jsonl) · [六图循环](ladder-challenger.jsonl)

以对最难对手的单局胜率优先，其次比较三个对手的单局胜率之和、最弱及合计换位胜率、平均净分。冻结胜者之后，在 67203141～67203146 六张图上与旧三强完成四人循环。独立验收使用 `random.Random(34211127).sample(range(30000000,67000000),51)` 得到的 51 个种子，目标为每个对手同时赢下至少 82/102 单局、41/51 张换位图。每三张图按种子升序另计一场六局制。区间按独立地图计算。实际比赛手绘地图和外队对手另计。

| 验收对手 | 单局 | 换位地图 | 六局制 | 换位胜率 95% 区间 |
| --- | ---: | ---: | ---: | ---: |
| anneal | 83/102 | 48/51 | 17/17 | 84.1%～98.0% |
| neural | 72/102 | 42/51 | 16/17 | 69.8%～90.4% |
| adaptive_exposure | 74/102 | 39/51 | 16/17 | 63.2%～86.0% |

306 局完整验收中，expedition 对 anneal 同时过线，对 neural 仅换位地图过线，对 adaptive_exposure 两项均未过线。该版发布为第一轮阶段成果。对手在单局内更早建立领土优势时，仍需改善较弱出生位的围地和争核收益。 [独立验收逐局](validation.jsonl)

实验分支按候选名保存四文件快照，每个快照都含独立 README。复现时把对应候选放入本仓库的 `.bench/candidates/<名称>` 下。运行以下命令可对某个候选重放独立验收，支持在相同源码与种子上加 `--resume` 续跑。[迭代源码备份](https://github.com/linxiaohil/team097_final/tree/experiments/championship)

```powershell
$seeds = (python -c "import random; print(*random.Random(34211127).sample(range(30000000,67000000),51))").Split(' ')
$bot = 'expedition'
python -B tools/matches.py --pair $bot anneal --pair $bot neural --pair $bot adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 3 --out .bench/repeat-championship.jsonl
```

## 第二轮筛选与复赛

4 张新开发图使用 `Random(5844193).sample(range(68000000,75000000),4)`。12 个候选分别对三个固定基线同图换位，共 288 局。ring、relay 的最弱对阵均为 6/8，总单局均为 20/24，ring 在换位地图表现占优。oracle 的最弱对阵也是 6/8，总单局为 19/24。[第二轮筛选逐局](development-2.jsonl)

ring 和 relay 与 expedition 在 `Random(642901).sample(range(75000000,81000000),7)` 抽取的 7 张新图上复赛。每组对阵 14 局，下表为单局胜场。

| 策略 | anneal | neural | adaptive_exposure | 换位地图合计 |
| --- | ---: | ---: | ---: | ---: |
| relay | 12/14 | 10/14 | 10/14 | 18/21 |
| expedition | 9/14 | 10/14 | 12/14 | 15/21 |
| ring | 12/14 | 8/14 | 12/14 | 17/21 |

relay 的最弱单局胜场由同批 expedition 的 9/14 提升至 10/14。relay 在闭合估价中计入沿途新拾取晶核在闭合之后的剩余价值，按对手能否先到标记折价，继续采用 expedition 的跨回合路径和安全复核。[第二轮复赛逐局](semifinal-2.jsonl)

## 第二轮独立验收与循环

冻结 relay 后，以 `Random(73221690).sample(range(81000000,90000000),51)` 抽取 51 张预留图。仍采用每个对手至少 82/102 单局、41/51 张换位地图的双门槛。

| 对手 | 单局 | 换位地图 | 六局制 | 换位胜率 95% 区间 |
| --- | ---: | ---: | ---: | ---: |
| anneal | 78/102（76.5%） | 42/51（82.4%） | 17/17 | 69.8%～90.4% |
| neural | 75/102（73.5%） | 42/51（82.4%） | 14/17 | 69.8%～90.4% |
| adaptive_exposure | 83/102（81.4%） | 45/51（88.2%） | 17/17 | 76.6%～94.5% |

三个对手的换位地图胜率均超过 80%，其中对 adaptive_exposure 同时通过单局门槛。与 expedition 首轮独立验收相比，最弱单局从 72/102 升至 75/102。两个估计来自不同的地图批次，2.9 个百分点的差异不足以确认稳定提升。保留 v1.3.0 expedition 为默认发布版，relay 保存在实验分支。[51 图逐局](validation-2.jsonl) · [relay 冻结源码](https://github.com/linxiaohil/team097_final/tree/18c0fb9/relay)

第二轮沿用首轮六图循环的地图和三基线构建。relay 排名第一，六局制 6/6，换位地图 17/18，单局 33/36，正常局净分 +45,451。同期六图种子在筛选、复赛和独立验收中均未使用。[循环逐局](ladder-challenger-2.jsonl) · [四强排名](../../RANKINGS.md)

复现时使用实验分支的冻结四文件，将 relay 放在本仓库的 `.bench/candidates/relay`，在本仓库根目录运行。并发上限为 5，构建串行预编译。

```powershell
$seeds = (python -c "from random import Random; print(*Random(73221690).sample(range(81000000,90000000),51))").Split(' ')
python -B tools/matches.py --pair relay anneal --pair relay neural --pair relay adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 3 --out .bench/repeat-relay-validation.jsonl
```

## 第三轮 200 图扩展验收

comet 从 relay 派生，将争核拆为拾取前和持核返程两段。拾取前最多搜索 26 回合，拾取后按两步移动再搜索至多 13 回合。搜索检查缺陷、朝向、轮廓和对手到达时间，并按返程后剩余的持核时间估价。[comet 冻结源码](https://github.com/linxiaohil/team097_final/tree/bca1dd2/comet)

赛前冻结 200 个不重复的随机地图种子。每张地图用相同晶核序列对三个基线各换位两局，总计 1,200 局。每个对手至少需赢 321/400 单局和 161/200 张换位地图，才同时严格超过 80%。六局制按种子顺序每三图一场，其余两张图仍计入单局与换位地图成绩。[冻结种子](comet-200.jsonl.seeds.json) · [逐局记录](comet-200.jsonl)

| 对手 | 0 号位胜–负 | 1 号位胜–负 | 单局胜率 | 换位地图胜率 | 地图胜率 Wilson 95% 区间 | 六局制胜场 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| anneal | 165–35 | 152–48 | 317/400（79.25%） | 170/200（85.0%） | 79.4%～89.3% | 62/66 |
| neural | 165–35 | 151–49 | 316/400（79.0%） | 173/200（86.5%） | 81.1%～90.5% | 62/66 |
| adaptive_exposure | 156–44 | 160–40 | 316/400（79.0%） | 178/200（89.0%） | 83.9%～92.6% | 66/66 |

实测换位地图胜率对三家均超过 80%。单局对 anneal 距至少 321 胜的门槛差 4 局，对 neural、adaptive_exposure 各差 5 局，双门槛未达成。对 anneal 和 neural，comet 的 0 号位各赢 165 局，1 号位分别赢 152 和 151 局。胜率口径均使用全部预定对局。[验收排名](../../RANKINGS.md)

逐局核验确认每个对手 400 局、200 个种子各两个座位，晶核种子与地图种子相同，四个构建摘要和赛前冻结值一致。1,200 局全部打满 600 回合。双方无响应错误或超过 100 毫秒的响应。往返耗时如下。

| 策略 | 构建摘要 | 平均耗时（毫秒） | 单回合最大耗时（毫秒） |
| --- | --- | ---: | ---: |
| comet | `a3cb64a06b645a60` | 9.219 | 47.637 |
| anneal | `779bebf344c16cb0` | 12.086 | 67.817 |
| neural | `f68d40b0b384e73a` | 6.173 | 40.743 |
| adaptive_exposure | `feb373899b530aed` | 6.201 | 40.118 |

复现时在决赛仓库根目录运行，冻结的 comet 四文件位于 `.bench/candidates/comet`。

```powershell
$seeds = Get-Content -Raw results/championship/comet-200.jsonl.seeds.json | ConvertFrom-Json
python -B tools/matches.py --pair comet anneal --pair comet neural --pair comet adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 3 --out .bench/repeat-comet-200.jsonl
```

## 第四轮 meridian 50 图验收与四强循环

meridian 以 comet 为基础，在闭合估值中扣除轮廓被截时可能送出的动态赏金和失去的持核时间。起圈、已规划路线、退火与常规闭合统一使用这项估值。持核且轮廓受威胁，或领先时较长轮廓受威胁，会按现有安全约束优先寻找提前闭合的路线。[meridian 冻结源码及失利诊断](https://github.com/linxiaohil/team097_final/tree/6b1118f/meridian)

本轮复用原 meridian 200 图赛程冻结清单中的前 50 张，沿用已经完成的 300 局，未重新抽样。本地原始档案保留 672 局，其中其余 372 局未纳入本轮。每对在同一地图和晶核种子下交换座位，打 100 局。每个对手须同时赢至少 81/100 单局、41/50 张换位地图，才达到两项实测胜率均严格超过 80% 的门槛。[冻结种子](meridian-50.jsonl.seeds.json) · [验收逐局记录](meridian-50.jsonl)

三个基线也在同一批种子上两两对战。六个对阵共 600 局，排名依次为 meridian、anneal、adaptive_exposure、neural，六局制胜场分别为 46/48、20/48、16/48、14/48。每对按种子升序每三张图组成一场六局制，共 16 场，余下两张图计入地图与单局统计。原 meridian 200 图队列已中止。[基线逐局记录](meridian-ladder-anchors-50.jsonl) · [四强循环榜](../../RANKINGS.md)

| 对手 | meridian 座位 0 | meridian 座位 1 | 单局 | 换位地图 | 地图 Wilson 95% 区间 | 六局制 | 距门槛 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| anneal | 37/50 | 43/50 | 80/100 | 40/50 | 67.0%～88.8% | 15/16 | 单局和地图各差 1 胜 |
| neural | 39/50 | 39/50 | 78/100 | 42/50 | 71.5%～91.7% | 15/16 | 单局差 3 胜 |
| adaptive_exposure | 46/50 | 41/50 | 87/100 | 47/50 | 83.8%～97.9% | 16/16 | 两项均达标 |

300 局全部完成 600 回合，双方各座位均零响应错误，且没有达到 100 毫秒的响应。下表按 meridian 的出生座位分别汇总，耗时为裁判记录的请求往返时间，单位为毫秒。

| 对手 | meridian 座位 | meridian 平均 / 最大 | 对手平均 / 最大 |
| --- | ---: | ---: | ---: |
| anneal | 0 | 9.543 / 46.059 | 11.813 / 64.077 |
| anneal | 1 | 9.235 / 41.505 | 12.152 / 58.719 |
| neural | 0 | 9.223 / 44.469 | 5.990 / 35.212 |
| neural | 1 | 8.918 / 42.160 | 6.270 / 36.485 |
| adaptive_exposure | 0 | 9.507 / 43.735 | 5.976 / 38.809 |
| adaptive_exposure | 1 | 8.954 / 50.501 | 6.185 / 35.946 |

复现时使用冻结的四文件，将策略放在 `.bench/candidates/meridian`，在决赛仓库根目录运行下列命令。

```powershell
$seeds = Get-Content -Raw results/championship/meridian-50.jsonl.seeds.json | ConvertFrom-Json
python -B tools/matches.py --pair meridian anneal --pair meridian neural --pair meridian adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 3 --out .bench/repeat-meridian-50.jsonl
python -B tools/matches.py --pair anneal neural --pair anneal adaptive_exposure --pair neural adaptive_exposure --seeds $seeds --build-jobs 1 --jobs 3 --out .bench/repeat-meridian-ladder-anchors-50.jsonl
```

## 第五轮 equinox 的座位归一化

equinox 继承 meridian，将 1 号座位的地图和局面旋转 180°、交换双方编号，让规划器在相同的初始朝向下搜索。测试使用另一批赛前冻结的 50 个随机种子，按座位换边，共 300 局。三组均打满 600 回合，双方累计零响应错误。[源码](https://github.com/linxiaohil/team097_final/tree/456514e/equinox) · [种子](equinox-50.jsonl.seeds.json) · [逐局记录](equinox-50.jsonl)

| 对手 | 单局胜场 | 换位地图胜场 | 六局制胜场 |
| --- | ---: | ---: | ---: |
| anneal | 80/100 | 45/50 | 16/16 |
| neural | 69/100 | 39/50 | 14/16 |
| adaptive_exposure | 76/100 | 43/50 | 14/16 |

这批图上的最弱对阵是 neural。座位归一化候选未达到三家单局和换位胜率均严格超过 80% 的验收线，保留为实验版。两版使用不同的地图，胜率差也包含抽样波动。
