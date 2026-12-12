# 决赛策略排名

本页由 `python -B tools/rankings.py` 从仓库的决赛裁判记录生成。推送新的决赛记录时，GitHub Actions 会复算排名、生成运行摘要，并在分支仍对应同一提交时更新本页。

每个构建保留结果中的摘要，显示前八位。v1.0.0 的 `submission` 在已知构建 `ec188d5cae6244d9` 上指向 `adaptive`，其他摘要独立统计。

每张地图使用相同地图与晶核种子，双方换位打两局。每个对阵按种子升序每三张图组成一场六局制对决。两局和六局均先比较胜局数，打平后比较正常局的总分、总领先回合数、总响应时间。全为双败时记双败，其余裁判应裁定但本地无胜方的场次保留为未定。

历史共同对手排名按最弱对阵的地图胜数、总地图胜数、总单局胜数依次排序。相同排名键并列。历史共同对手表的顺序为单局 · 两局换位 · 六局，数据为胜场／总场。同一地图对多个对手重复使用，合计胜率的分母不能视为独立地图数。不同批次和对阵强度不能合成全局名次。

## 六个发布版 · 40 图循环榜

六个固定构建在同一批 40 张地图上两两交手，每对换位打 80 局，共 1,200 局。每对按种子升序每三张图组成一场六局制，共 13 场，余下 1 张图计入地图和单局成绩。每个版本的分母分别为 400 单局、200 场换位地图对决和 65 场六局制。 [冻结种子清单](results/top-six/league.jsonl.seeds.json)

[逐局记录](results/top-six/league.jsonl)

### 循环名次

依次按六局制胜场、换位地图胜场、单局胜场和正常局净分排序。全部指标相同则并列。

| 名次 | 策略构建 | 六局制胜场 | 换位地图胜场 | 单局胜场 | 正常局净分 |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | `relay` `dd43a8b9` | 40/65 | 118/200 | 231/400 | +85,131 |
| 2 | `meridian` `6bfb97ad` | 40/65 | 108/200 | 213/400 | +45,949 |
| 3 | `comet` `a3cb64a0` | 39/65 | 120/200 | 231/400 | +75,726 |
| 4 | `expedition` `d6814bae` | 37/65 | 118/200 | 220/400 | +59,943 |
| 5 | `equinox` `34e3e08c` | 35/65 | 109/200 | 211/400 | +32,561 |
| 6 | `anneal` `779bebf3` | 4/65 | 27/200 | 94/400 | -299,310 |

### 单局胜率名次

按胜局数占全部单局的比例排序，胜率相同则并列。无胜方的单局计入分母。

| 名次 | 策略构建 | 单局胜场 | 单局胜率 |
| ---: | --- | ---: | ---: |
| 1 | `comet` `a3cb64a0` | 231/400 | 57.8% |
| 1 | `relay` `dd43a8b9` | 231/400 | 57.8% |
| 3 | `expedition` `d6814bae` | 220/400 | 55.0% |
| 4 | `meridian` `6bfb97ad` | 213/400 | 53.2% |
| 5 | `equinox` `34e3e08c` | 211/400 | 52.8% |
| 6 | `anneal` `779bebf3` | 94/400 | 23.5% |

### 逐对单局胜场

每格为行策略对列策略的单局胜场，占该对阵 80 局。

| 行策略 | comet | relay | expedition | meridian | equinox | anneal |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| comet | — | 37/80 | 41/80 | 45/80 | 47/80 | 61/80 |
| relay | 43/80 | — | 45/80 | 39/80 | 42/80 | 62/80 |
| expedition | 39/80 | 35/80 | — | 42/80 | 44/80 | 60/80 |
| meridian | 35/80 | 41/80 | 38/80 | — | 37/80 | 62/80 |
| equinox | 33/80 | 38/80 | 36/80 | 43/80 | — | 61/80 |
| anneal | 19/80 | 18/80 | 20/80 | 18/80 | 19/80 | — |

## 合流对六强赛前三名

各版使用同一批 40 张地图、相同晶核种子和座位，与三名对手各打 80 局。按种子升序每三图结算一场六局制，余下一图计入单局和换位成绩。后续迭代复用开发地图。[迭代分析](results/fusion/README.md)

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `confluence` `df592507` | `relay` `dd43a8b9` | 41/80 | 19/40（47.5%） | 32.9%～62.5% | 6/13 | 80,958–83,794 | [confluence-40](results/fusion/confluence-40.jsonl) |
| `confluence` `df592507` | `meridian` `6bfb97ad` | 36/80 | 17/40（42.5%） | 28.5%～57.8% | 6/13 | 78,076–86,857 | [confluence-40](results/fusion/confluence-40.jsonl) |
| `confluence` `df592507` | `comet` `a3cb64a0` | 35/80 | 18/40（45.0%） | 30.7%～60.2% | 5/13 | 76,107–91,257 | [confluence-40](results/fusion/confluence-40.jsonl) |
| `confluence_v2` `f2be2e98` | `relay` `dd43a8b9` | 45/80 | 27/40（67.5%） | 52.0%～79.9% | 7/13 | 87,235–76,599 | [confluence_v2-40](results/fusion/confluence_v2-40.jsonl) |
| `confluence_v2` `f2be2e98` | `meridian` `6bfb97ad` | 39/80 | 18/40（45.0%） | 30.7%～60.2% | 5/13 | 78,813–85,626 | [confluence_v2-40](results/fusion/confluence_v2-40.jsonl) |
| `confluence_v2` `f2be2e98` | `comet` `a3cb64a0` | 44/80 | 24/40（60.0%） | 44.6%～73.7% | 7/13 | 85,933–79,033 | [confluence_v2-40](results/fusion/confluence_v2-40.jsonl) |
| `confluence_v3` `cccf1148` | `relay` `dd43a8b9` | 45/80 | 27/40（67.5%） | 52.0%～79.9% | 7/13 | 87,235–76,599 | [confluence_v3-40](results/fusion/confluence_v3-40.jsonl) |
| `confluence_v3` `cccf1148` | `meridian` `6bfb97ad` | 39/80 | 18/40（45.0%） | 30.7%～60.2% | 5/13 | 78,813–85,626 | [confluence_v3-40](results/fusion/confluence_v3-40.jsonl) |
| `confluence_v3` `cccf1148` | `comet` `a3cb64a0` | 45/80 | 25/40（62.5%） | 47.0%～75.8% | 7/13 | 87,068–78,169 | [confluence_v3-40](results/fusion/confluence_v3-40.jsonl) |

## 七策略手绘图循环榜

七个固定构建在 custom01、custom02 上两两换位，晶核种子均为 1。每个策略打 24 局、12 组换位对决。先按换位胜场排序，平手依次按单局胜场和正常局净分排序。

| 名次 | 策略 | custom01 换位胜场 | custom02 换位胜场 | 换位合计 | 单局胜场 | 单局胜率 | 净分 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | relay | 5/6 | 3/6 | 8/12 | 15/24 | 62.5% | +4,408 |
| 2 | confluence_v3 | 3/6 | 5/6 | 8/12 | 14/24 | 58.3% | +8,000 |
| 3 | expedition | 4/6 | 4/6 | 8/12 | 13/24 | 54.2% | +1,179 |
| 4 | comet | 4/6 | 4/6 | 8/12 | 12/24 | 50.0% | +1,095 |
| 5 | meridian | 2/6 | 3/6 | 5/12 | 13/24 | 54.2% | +1,059 |
| 6 | equinox | 3/6 | 2/6 | 5/12 | 12/24 | 50.0% | +3,069 |
| 7 | anneal | 0/6 | 0/6 | 0/12 | 5/24 | 20.8% | -18,810 |

表内为行策略对列策略的单局胜场，每对共 4 局。

| 策略 | relay | confluence_v3 | expedition | comet | meridian | equinox | anneal |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| relay | — | 1 | 2 | 3 | 4 | 3 | 2 |
| confluence_v3 | 3 | — | 3 | 3 | 1 | 1 | 3 |
| expedition | 2 | 1 | — | 3 | 1 | 3 | 3 |
| comet | 1 | 1 | 1 | — | 2 | 3 | 4 |
| meridian | 0 | 3 | 3 | 2 | — | 2 | 3 |
| equinox | 1 | 3 | 1 | 1 | 2 | — | 4 |
| anneal | 2 | 1 | 1 | 0 | 1 | 0 | — |

原有 24 局与新增 60 局使用相同地图、晶核种子和构建。[合流三版逐座位比分](results/handdrawn/README.md) · [custom01 新增 30 局](results/handdrawn/custom01-peers.jsonl) · [custom02 新增 30 局](results/handdrawn/custom02-peers.jsonl)

## 守点与反制三方循环

三方在 40 张共同随机地图上换位，共 240 局。按种子升序每三图结算一场六局制。排名依次比较六局制、换位、单局胜场与净分。[实验报告及手绘图结果](results/marker-control/README.md)

| 名次 | 策略 | 六局制 | 换位 | 单局 | 净分 |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | `marker_camp` `81dedb65` | 15/26 | 34/80 | 86/160 | +4,031 |
| 2 | `relay` `dd43a8b9` | 12/26 | 46/80 | 81/160 | +439 |
| 3 | `marker_denial` `735c33e1` | 12/26 | 40/80 | 73/160 | -4,470 |

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `marker_camp` `81dedb65` | `marker_denial` `735c33e1` | 44/80 | 17/40（42.5%） | 28.5%～57.8% | 7/13 | 81,762–81,863 | [random40](results/marker-control/random40.jsonl) |
| `marker_camp` `81dedb65` | `relay` `dd43a8b9` | 42/80 | 17/40（42.5%） | 28.5%～57.8% | 8/13 | 83,684–79,552 | [random40](results/marker-control/random40.jsonl) |
| `marker_denial` `735c33e1` | `relay` `dd43a8b9` | 37/80 | 17/40（42.5%） | 28.5%～57.8% | 6/13 | 79,848–84,419 | [control40](results/marker-control/control40.jsonl) |

## relay 持核防守试验

两张手绘图上两种晶核序列的换位复测，以及对合流三版的 40 图配对结果。[胜场、被持核者截断次数与样本口径](results/core-defense/README.md)

## 四强同图循环榜

### 第一轮

三位基线和冻结候选两两交手。每对使用种子 67203141～67203146，同图换位共 12 局，分为两场六局制。全循环按六局胜数、换位地图胜数、单局胜数、正常局净分排序。相同排名键并列。地图胜率区间按单张地图计算。

#### `expedition` `d6814bae` 所在循环

| 名次 | 策略构建 | 六局胜场 | 换位地图胜场 | 单局胜场 | 正常局总得分 | 正常局净分 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | `expedition` `d6814bae` | 4/6 | 12/18 | 21/36 | 42,163 | +12,136 |
| 2 | `neural` `f68d40b0` | 3/6 | 8/18 | 17/36 | 34,160 | -4,179 |
| 3 | `anneal` `779bebf3` | 3/6 | 7/18 | 16/36 | 32,214 | -5,483 |
| 4 | `adaptive_exposure` `feb37389` | 2/6 | 9/18 | 18/36 | 34,038 | -2,474 |

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `adaptive_exposure` `feb37389` | `anneal` `779bebf3` | 6/12 | 4/6（66.7%） | 30.0%～90.3% | 1/2 | 11,906–10,833 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `expedition` `d6814bae` | `adaptive_exposure` `feb37389` | 5/12 | 2/6（33.3%） | 9.7%～70.0% | 1/2 | 12,044–11,947 | [ladder-challenger](results/championship/ladder-challenger.jsonl) |
| `adaptive_exposure` `feb37389` | `neural` `f68d40b0` | 5/12 | 1/6（16.7%） | 3.0%～56.4% | 0/2 | 10,185–13,635 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `expedition` `d6814bae` | `anneal` `779bebf3` | 7/12 | 4/6（66.7%） | 30.0%～90.3% | 1/2 | 12,972–10,374 | [ladder-challenger](results/championship/ladder-challenger.jsonl) |
| `anneal` `779bebf3` | `neural` `f68d40b0` | 5/12 | 3/6（50.0%） | 18.8%～81.2% | 1/2 | 11,007–12,819 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `expedition` `d6814bae` | `neural` `f68d40b0` | 9/12 | 6/6（100.0%） | 61.0%～100.0% | 2/2 | 17,147–7,706 | [ladder-challenger](results/championship/ladder-challenger.jsonl) |


### 第二轮

三位基线和冻结候选两两交手。每对使用种子 67203141～67203146，同图换位共 12 局，分为两场六局制。全循环按六局胜数、换位地图胜数、单局胜数、正常局净分排序。相同排名键并列。地图胜率区间按单张地图计算。

#### `relay` `dd43a8b9` 所在循环

| 名次 | 策略构建 | 六局胜场 | 换位地图胜场 | 单局胜场 | 正常局总得分 | 正常局净分 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | `relay` `dd43a8b9` | 6/6 | 17/18 | 33/36 | 59,793 | +45,451 |
| 2 | `neural` `f68d40b0` | 3/6 | 9/18 | 17/36 | 33,102 | -5,168 |
| 3 | `anneal` `779bebf3` | 2/6 | 5/18 | 11/36 | 25,880 | -19,740 |
| 4 | `adaptive_exposure` `feb37389` | 1/6 | 5/18 | 11/36 | 25,745 | -20,543 |

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `adaptive_exposure` `feb37389` | `anneal` `779bebf3` | 6/12 | 4/6（66.7%） | 30.0%～90.3% | 1/2 | 11,906–10,833 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `adaptive_exposure` `feb37389` | `neural` `f68d40b0` | 5/12 | 1/6（16.7%） | 3.0%～56.4% | 0/2 | 10,185–13,635 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `relay` `dd43a8b9` | `adaptive_exposure` `feb37389` | 12/12 | 6/6（100.0%） | 61.0%～100.0% | 2/2 | 21,820–3,654 | [ladder-challenger-2](results/championship/ladder-challenger-2.jsonl) |
| `anneal` `779bebf3` | `neural` `f68d40b0` | 5/12 | 3/6（50.0%） | 18.8%～81.2% | 1/2 | 11,007–12,819 | [ladder-anchors](results/championship/ladder-anchors.jsonl) |
| `relay` `dd43a8b9` | `anneal` `779bebf3` | 12/12 | 6/6（100.0%） | 61.0%～100.0% | 2/2 | 20,895–4,040 | [ladder-challenger-2](results/championship/ladder-challenger-2.jsonl) |
| `relay` `dd43a8b9` | `neural` `f68d40b0` | 9/12 | 5/6（83.3%） | 43.6%～97.0% | 2/2 | 17,078–6,648 | [ladder-challenger-2](results/championship/ladder-challenger-2.jsonl) |


### 扩展轮 · 50 张预先冻结随机图

三位基线和冻结候选两两交手。六对共用 [meridian 冻结种子清单](results/championship/meridian-50.jsonl.seeds.json)。每对 50 张地图、100 局同图换位。按种子升序每三张图组成一场六局制，共 16 场。余下两张图计入地图与单局统计。每名策略在全循环的统计分母为 48 场六局制、150 张换位地图和 300 局。全循环按六局胜数、换位地图胜数、单局胜数、正常局净分排序。相同排名键并列。地图胜率区间按单张地图计算。

#### `meridian` `6bfb97ad` 所在循环

| 名次 | 策略构建 | 六局胜场 | 换位地图胜场 | 单局胜场 | 正常局总得分 | 正常局净分 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | `meridian` `6bfb97ad` | 46/48 | 129/150 | 245/300 | 446,531 | +271,584 |
| 2 | `anneal` `779bebf3` | 20/48 | 62/150 | 120/300 | 263,282 | -83,526 |
| 3 | `adaptive_exposure` `feb37389` | 16/48 | 52/150 | 113/300 | 257,012 | -99,542 |
| 4 | `neural` `f68d40b0` | 14/48 | 57/150 | 122/300 | 262,522 | -88,516 |

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `adaptive_exposure` `feb37389` | `anneal` `779bebf3` | 53/100 | 25/50（50.0%） | 36.6%～63.4% | 7/16 | 102,131–98,554 | [meridian-ladder-anchors-50](results/championship/meridian-ladder-anchors-50.jsonl) |
| `meridian` `6bfb97ad` | `adaptive_exposure` `feb37389` | 87/100 | 47/50（94.0%） | 83.8%～97.9% | 16/16 | 158,337–49,821 | [meridian-50](results/championship/meridian-50.jsonl) |
| `adaptive_exposure` `feb37389` | `neural` `f68d40b0` | 47/100 | 24/50（48.0%） | 34.8%～61.5% | 9/16 | 105,060–99,663 | [meridian-ladder-anchors-50](results/championship/meridian-ladder-anchors-50.jsonl) |
| `meridian` `6bfb97ad` | `anneal` `779bebf3` | 80/100 | 40/50（80.0%） | 67.0%～88.8% | 15/16 | 146,140–60,804 | [meridian-50](results/championship/meridian-50.jsonl) |
| `anneal` `779bebf3` | `neural` `f68d40b0` | 53/100 | 27/50（54.0%） | 40.4%～67.0% | 10/16 | 103,924–98,537 | [meridian-ladder-anchors-50](results/championship/meridian-ladder-anchors-50.jsonl) |
| `meridian` `6bfb97ad` | `neural` `f68d40b0` | 78/100 | 42/50（84.0%） | 71.5%～91.7% | 15/16 | 142,054–64,322 | [meridian-50](results/championship/meridian-50.jsonl) |


## 三对手 80% 门槛验收

### 第一轮 · 51 张预留图

每组对阵使用 51 张预先抽取的地图，均同图交换出生点。单局与六局制结果一并列出。每个对手均须至少赢 82/102 单局和 41/51 张换位地图，两种实测比例均超过 80%。区间为按地图计算的 Wilson 95% 区间。

#### `expedition` `d6814bae`

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `expedition` `d6814bae` | `adaptive_exposure` `feb37389` | 74/102 | 39/51（76.5%） | 63.2%～86.0% | 16/17 | 137,611–71,260 | [validation](results/championship/validation.jsonl) |
| `expedition` `d6814bae` | `anneal` `779bebf3` | 83/102 | 48/51（94.1%） | 84.1%～98.0% | 17/17 | 151,004–62,387 | [validation](results/championship/validation.jsonl) |
| `expedition` `d6814bae` | `neural` `f68d40b0` | 72/102 | 42/51（82.4%） | 69.8%～90.4% | 16/17 | 138,923–72,019 | [validation](results/championship/validation.jsonl) |

尚未达到三个对手各超过 80% 的门槛。


### 第二轮 · 另一批 51 张预留图

每组对阵使用 51 张预先抽取的地图，均同图交换出生点。单局与六局制结果一并列出。每个对手均须至少赢 82/102 单局和 41/51 张换位地图，两种实测比例均超过 80%。区间为按地图计算的 Wilson 95% 区间。

#### `relay` `dd43a8b9`

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `relay` `dd43a8b9` | `adaptive_exposure` `feb37389` | 83/102 | 45/51（88.2%） | 76.6%～94.5% | 17/17 | 149,675–59,954 | [validation-2](results/championship/validation-2.jsonl) |
| `relay` `dd43a8b9` | `anneal` `779bebf3` | 78/102 | 42/51（82.4%） | 69.8%～90.4% | 17/17 | 146,655–66,816 | [validation-2](results/championship/validation-2.jsonl) |
| `relay` `dd43a8b9` | `neural` `f68d40b0` | 75/102 | 42/51（82.4%） | 69.8%～90.4% | 14/17 | 137,401–72,592 | [validation-2](results/championship/validation-2.jsonl) |

尚未达到三个对手各超过 80% 的门槛。


### 扩展验收 · comet · 200 张预先冻结随机图

对三个固定构建分别进行 200 张地图、400 局同图换位。每名对手均须至少赢 321/400 单局和 161/200 张换位地图，两项实测胜率均严格超过 80%。六局制只统计每三张图组成的 66 场，剩余两张计入单局与地图统计。区间为按地图计算的 Wilson 95% 区间。

[冻结种子清单](results/championship/comet-200.jsonl.seeds.json)

#### `comet` `a3cb64a0`

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `comet` `a3cb64a0` | `adaptive_exposure` `feb37389` | 316/400 | 178/200（89.0%） | 83.9%～92.6% | 66/66 | 579,737–243,405 | [comet-200](results/championship/comet-200.jsonl) |
| `comet` `a3cb64a0` | `anneal` `779bebf3` | 317/400 | 170/200（85.0%） | 79.4%～89.3% | 62/66 | 571,545–256,036 | [comet-200](results/championship/comet-200.jsonl) |
| `comet` `a3cb64a0` | `neural` `f68d40b0` | 316/400 | 173/200（86.5%） | 81.1%～90.5% | 62/66 | 581,117–245,985 | [comet-200](results/championship/comet-200.jsonl) |

尚未达到三个对手各超过 80% 的门槛。


### 扩展验收 · meridian · 50 张预先冻结随机图

对三个固定构建分别进行 50 张地图、100 局同图换位。每名对手均须至少赢 81/100 单局和 41/50 张换位地图，两项实测胜率均严格超过 80%。六局制只统计每三张图组成的 16 场，剩余两张计入单局与地图统计。区间为按地图计算的 Wilson 95% 区间。

[冻结种子清单](results/championship/meridian-50.jsonl.seeds.json)

#### `meridian` `6bfb97ad`

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `meridian` `6bfb97ad` | `adaptive_exposure` `feb37389` | 87/100 | 47/50（94.0%） | 83.8%～97.9% | 16/16 | 158,337–49,821 | [meridian-50](results/championship/meridian-50.jsonl) |
| `meridian` `6bfb97ad` | `anneal` `779bebf3` | 80/100 | 40/50（80.0%） | 67.0%～88.8% | 15/16 | 146,140–60,804 | [meridian-50](results/championship/meridian-50.jsonl) |
| `meridian` `6bfb97ad` | `neural` `f68d40b0` | 78/100 | 42/50（84.0%） | 71.5%～91.7% | 15/16 | 142,054–64,322 | [meridian-50](results/championship/meridian-50.jsonl) |

尚未达到三个对手各超过 80% 的门槛。


### 扩展验收 · equinox · 50 张预先冻结随机图

对三个固定构建分别进行 50 张地图、100 局同图换位。每名对手均须至少赢 81/100 单局和 41/50 张换位地图，两项实测胜率均严格超过 80%。六局制只统计每三张图组成的 16 场，剩余两张计入单局与地图统计。区间为按地图计算的 Wilson 95% 区间。

[冻结种子清单](results/championship/equinox-50.jsonl.seeds.json)

#### `equinox` `34e3e08c`

| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `equinox` `34e3e08c` | `adaptive_exposure` `feb37389` | 76/100 | 43/50（86.0%） | 73.8%～93.0% | 14/16 | 140,827–61,938 | [equinox-50](results/championship/equinox-50.jsonl) |
| `equinox` `34e3e08c` | `anneal` `779bebf3` | 80/100 | 45/50（90.0%） | 78.6%～95.7% | 16/16 | 145,810–57,617 | [equinox-50](results/championship/equinox-50.jsonl) |
| `equinox` `34e3e08c` | `neural` `f68d40b0` | 69/100 | 39/50（78.0%） | 64.8%～87.2% | 14/16 | 135,490–69,775 | [equinox-50](results/championship/equinox-50.jsonl) |

尚未达到三个对手各超过 80% 的门槛。


## 新策略独立验收

预留 51 图，每个候选须完成对 v1.1.0 `adaptive_exposure`、决赛 `c12` 和 `b2` 的整套换位。榜单仅纳入完成全部三组且共享对手构建的候选。

共同对手构建为 `adaptive_exposure` `74affe20`、`c12` `70c80e81`、`b2` `b6c2d74c`。

| 名次 | 候选构建 | adaptive_exposure | c12 | b2 | 合计 |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | `anneal` `e70b09aa` | 59/102 · 31/51 · 11/17 | 65/102 · 37/51 · 13/17 | 72/102 · 36/51 · 16/17 | 196/306 · 104/153 · 40/51 |
| 2 | `neural` `f68d40b0` | 55/102 · 27/51 · 11/17 | 72/102 · 39/51 · 15/17 | 61/102 · 29/51 · 14/17 | 188/306 · 95/153 · 40/51 |

### 同图升级对照

两位验收候选与 v1.1.0 在同一批图上对阵 c12、b2。每张图和对手单独统计，名次仅在表内比较。

共同对手构建为 `c12` `70c80e81`、`b2` `b6c2d74c`。

| 名次 | 候选构建 | c12 | b2 | 合计 |
| ---: | --- | ---: | ---: | ---: |
| 1 | `anneal` `e70b09aa` | 65/102 · 37/51 · 13/17 | 72/102 · 36/51 · 16/17 | 137/204 · 73/102 · 29/34 |
| 2 | `adaptive_exposure` `74affe20` | 71/102 · 36/51 · 14/17 | 66/102 · 31/51 · 16/17 | 137/204 · 67/102 · 30/34 |
| 3 | `neural` `f68d40b0` | 72/102 · 39/51 · 15/17 | 61/102 · 29/51 · 14/17 | 133/204 · 68/102 · 29/34 |

### 开发筛选

每对手 6 图。构建摘要包含共享头文件，即使只增加其他候选的代码也会改变摘要。开发记录按实际对手构建分别展示。

共同对手构建为 `adaptive_exposure` `27a38e64`、`c12` `b6187f0e`。

| 名次 | 候选构建 | adaptive_exposure | c12 | 合计 |
| ---: | --- | ---: | ---: | ---: |
| 1 | `anneal` `5dd51d27` | 7/12 · 4/6 · 2/2 | 10/12 · 5/6 · 2/2 | 17/24 · 9/12 · 4/4 |

共同对手构建为 `adaptive_exposure` `74affe20`、`c12` `70c80e81`。

| 名次 | 候选构建 | adaptive_exposure | c12 | 合计 |
| ---: | --- | ---: | ---: | ---: |
| 1 | `reward` `a623871b` | 2/12 · 2/6 · 0/2 | 8/12 · 4/6 · 1/2 | 10/24 · 6/12 · 1/4 |
| 2 | `hybrid` `ba8eb29b` | 4/12 · 1/6 · 0/2 | 8/12 · 4/6 · 1/2 | 12/24 · 5/12 · 1/4 |
| 3 | `python_tactical` `a59f96a2` | 2/12 · 0/6 · 0/2 | 2/12 · 1/6 · 0/2 | 4/24 · 1/12 · 0/4 |

共同对手构建为 `adaptive_exposure` `feb37389`、`c12` `0d7f5482`。

| 名次 | 候选构建 | adaptive_exposure | c12 | 合计 |
| ---: | --- | ---: | ---: | ---: |
| 1 | `neural` `f68d40b0` | 6/12 · 3/6 · 1/2 | 7/12 · 4/6 · 2/2 | 13/24 · 7/12 · 3/4 |

## v1.1.0 搜索预算独立验收

预留 51 图。两个预算版本在三个相同的决赛对手上比较，并保留直接交手记录。

共同对手构建为 `adaptive` `9e9d3501`、`c12` `ff2c250a`、`b2` `4b844f55`。

| 名次 | 候选构建 | adaptive | c12 | b2 | 合计 |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | `adaptive_exposure` `97ae64fd` | 70/102 · 36/51 · 14/17 | 72/102 · 41/51 · 14/17 | 65/102 · 35/51 · 13/17 | 207/306 · 112/153 · 41/51 |
| 2 | `adaptive_exposure_fast` `ddf79850` | 62/102 · 32/51 · 13/17 | 63/102 · 33/51 · 13/17 | 66/102 · 32/51 · 13/17 | 191/306 · 97/153 · 39/51 |

## 三策略直接交手（3 图友谊赛）

| 统计一方 | 对手 | 单局胜场 | 换位胜场 | 六局胜场 | 记录 |
| --- | --- | ---: | ---: | ---: | --- |
| `adaptive_exposure` `feb37389` | `anneal` `779bebf3` | 2/6 | 1/3 | 0/1 | [20261212](results/head-to-head/20261212.jsonl) |
| `adaptive_exposure` `feb37389` | `neural` `f68d40b0` | 2/6 | 0/3 | 0/1 | [20261212](results/head-to-head/20261212.jsonl) |
| `anneal` `779bebf3` | `neural` `f68d40b0` | 3/6 | 1/3 | 1/1 | [20261212](results/head-to-head/20261212.jsonl) |

## 独立验收对阵明细

| 统计一方 | 对手 | 单局胜场 | 换位胜场 | 六局胜场 | 记录 |
| --- | --- | ---: | ---: | ---: | --- |
| `adaptive_exposure` `74affe20` | `anneal` `e70b09aa` | 43/102 | 20/51 | 6/17 | [validation](results/finals-methods/validation.jsonl) |
| `anneal` `e70b09aa` | `b2` `b6c2d74c` | 72/102 | 36/51 | 16/17 | [validation](results/finals-methods/validation.jsonl) |
| `anneal` `e70b09aa` | `c12` `70c80e81` | 65/102 | 37/51 | 13/17 | [validation](results/finals-methods/validation.jsonl) |
| `anneal` `e70b09aa` | `random90` `9e3e32d6` | 57/102 | 30/51 | 8/17 | [anneal-ablation](results/finals-methods/anneal-ablation.jsonl) |
| `adaptive_exposure` `74affe20` | `b2` `b6c2d74c` | 66/102 | 31/51 | 16/17 | [baseline-validation](results/finals-methods/baseline-validation.jsonl) |
| `adaptive_exposure` `74affe20` | `c12` `70c80e81` | 71/102 | 36/51 | 14/17 | [baseline-validation](results/finals-methods/baseline-validation.jsonl) |
| `adaptive_exposure` `74affe20` | `neural` `f68d40b0` | 47/102 | 24/51 | 6/17 | [neural-validation](results/finals-methods/neural-validation.jsonl) |
| `b2` `b6c2d74c` | `neural` `f68d40b0` | 41/102 | 22/51 | 3/17 | [neural-validation](results/finals-methods/neural-validation.jsonl) |
| `c12` `70c80e81` | `neural` `f68d40b0` | 30/102 | 12/51 | 2/17 | [neural-validation](results/finals-methods/neural-validation.jsonl) |
| `adaptive` `9e9d3501` | `adaptive_exposure` `97ae64fd` | 32/102 | 15/51 | 3/17 | [validation](results/search-budget/validation.jsonl) |
| `adaptive_exposure` `97ae64fd` | `adaptive_exposure_fast` `ddf79850` | 48/102 | 22/51 | 8/17 | [validation](results/search-budget/validation.jsonl) |
| `adaptive_exposure` `97ae64fd` | `b2` `4b844f55` | 65/102 | 35/51 | 13/17 | [validation](results/search-budget/validation.jsonl) |
| `adaptive_exposure` `97ae64fd` | `c12` `ff2c250a` | 72/102 | 41/51 | 14/17 | [validation](results/search-budget/validation.jsonl) |
| `adaptive_exposure` `97ae64fd` | `team097_c12` `f194d689` | 95/102 | 51/51 | 17/17 | [validation](results/search-budget/validation.jsonl) |
| `adaptive` `9e9d3501` | `adaptive_exposure_fast` `ddf79850` | 40/102 | 19/51 | 4/17 | [low_budget](results/search-budget/low_budget.jsonl) |
| `adaptive_exposure_fast` `ddf79850` | `b2` `4b844f55` | 66/102 | 32/51 | 13/17 | [low_budget](results/search-budget/low_budget.jsonl) |
| `adaptive_exposure_fast` `ddf79850` | `c12` `ff2c250a` | 63/102 | 33/51 | 13/17 | [low_budget](results/search-budget/low_budget.jsonl) |
| `b2` `cf71e0b2` | `adaptive`（submission） `ec188d5c` | 7/12 | 4/6 | 1/2 | [acceptance](results/acceptance.jsonl) |
| `c12` `87af61c8` | `adaptive`（submission） `ec188d5c` | 6/12 | 3/6 | 1/2 | [acceptance](results/acceptance.jsonl) |
| `spar_attack_v2` `ddfb97e9` | `adaptive`（submission） `ec188d5c` | 0/12 | 0/6 | 0/2 | [acceptance](results/acceptance.jsonl) |
| `spar_raid` `b0c62981` | `adaptive`（submission） `ec188d5c` | 0/12 | 0/6 | 0/2 | [acceptance](results/acceptance.jsonl) |
| `adaptive`（submission） `ec188d5c` | `v2` `10e41cfb` | 9/12 | 4/6 | 2/2 | [acceptance](results/acceptance.jsonl) |
| `adaptive`（submission） `ec188d5c` | `v3` `b05a16a4` | 8/12 | 4/6 | 1/2 | [acceptance](results/acceptance.jsonl) |

## 发布源码复测（同图，单列）

| 统计一方 | 对手 | 单局胜场 | 换位胜场 | 六局胜场 | 记录 |
| --- | --- | ---: | ---: | ---: | --- |
| `adaptive_exposure` `feb37389` | `anneal` `779bebf3` | 43/102 | 20/51 | 6/17 | [release-recheck](results/finals-methods/release-recheck.jsonl) |

## 开发对阵明细

| 统计一方 | 对手 | 单局胜场 | 换位胜场 | 六局胜场 | 记录 |
| --- | --- | ---: | ---: | ---: | --- |
| `b2` `ca756e15` | `team097_b2` `ca73dc6d` | 6/6 | 3/3 | 1/1 | [migration](results/migration.jsonl) |
| `c12` `f992f587` | `team097_c12` `f194d689` | 6/6 | 3/3 | 1/1 | [migration](results/migration.jsonl) |
| `team097_v2` `5cfb79d6` | `v2` `df3d514b` | 2/6 | 0/3 | 0/1 | [migration](results/migration.jsonl) |
| `team097_v3` `417b6f09` | `v3` `fc38fb68` | 0/6 | 0/3 | 0/1 | [migration](results/migration.jsonl) |
| `b2` `ca756e15` | `c12` `f992f587` | 3/6 | 1/3 | 0/1 | [league](results/league.jsonl) |
| `b2` `ca756e15` | `v2` `df3d514b` | 4/6 | 3/3 | 1/1 | [league](results/league.jsonl) |
| `b2` `ca756e15` | `v3` `fc38fb68` | 3/6 | 2/3 | 1/1 | [league](results/league.jsonl) |
| `c12` `f992f587` | `v2` `df3d514b` | 4/6 | 3/3 | 1/1 | [league](results/league.jsonl) |
| `c12` `f992f587` | `v3` `fc38fb68` | 0/6 | 0/3 | 0/1 | [league](results/league.jsonl) |
| `v2` `df3d514b` | `v3` `fc38fb68` | 3/6 | 1/3 | 0/1 | [league](results/league.jsonl) |
| `b2` `b882b7ab` | `core` `8c08010a` | 2/6 | 1/3 | 0/1 | [tuning](results/tuning.jsonl) |
| `b2` `b882b7ab` | `tempo` `47f1e3ad` | 3/6 | 2/3 | 1/1 | [tuning](results/tuning.jsonl) |
| `core` `8c08010a` | `tempo` `47f1e3ad` | 3/6 | 2/3 | 1/1 | [tuning](results/tuning.jsonl) |
| `core` `8c08010a` | `v3` `88cb7f1e` | 4/6 | 2/3 | 1/1 | [tuning](results/tuning.jsonl) |
| `tempo` `47f1e3ad` | `v3` `88cb7f1e` | 5/6 | 2/3 | 1/1 | [tuning](results/tuning.jsonl) |
| `adaptive` `200e99f7` | `b2` `cf71e0b2` | 6/6 | 3/3 | 1/1 | [refinement](results/refinement.jsonl) |
| `adaptive` `200e99f7` | `core` `d8d719f4` | 3/6 | 3/3 | 1/1 | [refinement](results/refinement.jsonl) |
| `adaptive` `200e99f7` | `tempo` `b62c3852` | 3/6 | 1/3 | 0/1 | [refinement](results/refinement.jsonl) |
| `b2` `cf71e0b2` | `core` `d8d719f4` | 1/6 | 1/3 | 0/1 | [refinement](results/refinement.jsonl) |
| `core` `d8d719f4` | `tempo` `b62c3852` | 3/6 | 1/3 | 1/1 | [refinement](results/refinement.jsonl) |
| `adaptive` `1ff118de` | `adaptive_deep` `86687bd7` | 5/12 | 2/6 | 1/2 | [screen](results/search-budget/screen.jsonl) |
| `adaptive` `1ff118de` | `c12_deep` `0651f31a` | 7/12 | 2/6 | 2/2 | [screen](results/search-budget/screen.jsonl) |
| `adaptive_deep` `86687bd7` | `c12` `f87605f0` | 7/12 | 3/6 | 1/2 | [screen](results/search-budget/screen.jsonl) |
| `c12` `f87605f0` | `c12_clock` `91ac1fbe` | 6/12 | 3/6 | 1/2 | [screen](results/search-budget/screen.jsonl) |
| `c12` `f87605f0` | `c12_deep` `0651f31a` | 6/12 | 2/6 | 1/2 | [screen](results/search-budget/screen.jsonl) |
| `adaptive` `934d7ba1` | `adaptive_exposure` `bb2addeb` | 5/12 | 3/6 | 0/2 | [refine](results/search-budget/refine.jsonl) |
| `adaptive` `934d7ba1` | `c12_exposure` `5199e893` | 5/12 | 2/6 | 0/2 | [refine](results/search-budget/refine.jsonl) |
| `adaptive_exposure` `bb2addeb` | `c12` `f2369faa` | 8/12 | 6/6 | 2/2 | [refine](results/search-budget/refine.jsonl) |
| `adaptive_exposure` `bb2addeb` | `c12_deep` `6a779c24` | 9/12 | 5/6 | 2/2 | [refine](results/search-budget/refine.jsonl) |
| `c12` `f2369faa` | `c12_exposure` `5199e893` | 7/12 | 4/6 | 1/2 | [refine](results/search-budget/refine.jsonl) |
| `adaptive_exposure` `27a38e64` | `anneal` `5dd51d27` | 5/12 | 2/6 | 0/2 | [anneal-dev](results/finals-methods/anneal-dev.jsonl) |
| `anneal` `5dd51d27` | `c12` `b6187f0e` | 10/12 | 5/6 | 2/2 | [anneal-dev](results/finals-methods/anneal-dev.jsonl) |
| `adaptive_exposure` `74affe20` | `hybrid` `ba8eb29b` | 8/12 | 5/6 | 2/2 | [hybrid-dev](results/finals-methods/hybrid-dev.jsonl) |
| `c12` `70c80e81` | `hybrid` `ba8eb29b` | 4/12 | 2/6 | 1/2 | [hybrid-dev](results/finals-methods/hybrid-dev.jsonl) |
| `adaptive_exposure` `feb37389` | `neural` `f68d40b0` | 6/12 | 3/6 | 1/2 | [neural-dev](results/finals-methods/neural-dev.jsonl) |
| `c12` `0d7f5482` | `neural` `f68d40b0` | 5/12 | 2/6 | 0/2 | [neural-dev](results/finals-methods/neural-dev.jsonl) |
| `adaptive_exposure` `74affe20` | `python_tactical` `a59f96a2` | 10/12 | 6/6 | 2/2 | [tactics-dev](results/finals-methods/tactics-dev.jsonl) |
| `adaptive_exposure` `74affe20` | `reward` `a623871b` | 10/12 | 4/6 | 2/2 | [tactics-dev](results/finals-methods/tactics-dev.jsonl) |
| `c12` `70c80e81` | `python_tactical` `a59f96a2` | 10/12 | 5/6 | 2/2 | [tactics-dev](results/finals-methods/tactics-dev.jsonl) |
| `c12` `70c80e81` | `reward` `a623871b` | 4/12 | 2/6 | 1/2 | [tactics-dev](results/finals-methods/tactics-dev.jsonl) |

开发阶段各组地图较少，用于筛选和调参。部分初赛策略作为陪练运行在决赛裁判中，仍显示原始名称。v1.0.0 并行复测和原版热身记录保留在 [结果说明](results/README.md)。

## 策略索引

| 策略 | 版本说明 | 首次四文件标签 |
| --- | --- | --- |
| `adaptive` | [README](variants/adaptive/README.md) | [strategy-adaptive](https://github.com/linxiaohil/team097_final/tree/strategy-adaptive) |
| `adaptive_exposure` | [README](variants/adaptive_exposure/README.md) | [strategy-adaptive_exposure](https://github.com/linxiaohil/team097_final/tree/strategy-adaptive_exposure) |
| `adaptive_exposure_fast` | [README](variants/adaptive_exposure_fast/README.md) | [strategy-adaptive_exposure_fast](https://github.com/linxiaohil/team097_final/tree/strategy-adaptive_exposure_fast) |
| `anneal` | [README](variants/anneal/README.md) | [strategy-anneal](https://github.com/linxiaohil/team097_final/tree/strategy-anneal) |
| `b2` | [README](variants/b2/README.md) | [strategy-b2](https://github.com/linxiaohil/team097_final/tree/strategy-b2) |
| `c12` | [README](variants/c12/README.md) | [strategy-c12](https://github.com/linxiaohil/team097_final/tree/strategy-c12) |
| `comet` | [README](variants/comet/README.md) | [strategy-comet](https://github.com/linxiaohil/team097_final/tree/strategy-comet) |
| `confluence` | [README](variants/confluence/README.md) | [strategy-confluence](https://github.com/linxiaohil/team097_final/tree/strategy-confluence) |
| `confluence_v2` | [README](variants/confluence_v2/README.md) | [strategy-confluence_v2](https://github.com/linxiaohil/team097_final/tree/strategy-confluence_v2) |
| `confluence_v3` | [README](variants/confluence_v3/README.md) | [strategy-confluence_v3](https://github.com/linxiaohil/team097_final/tree/strategy-confluence_v3) |
| `core` | [README](variants/core/README.md) | [strategy-core](https://github.com/linxiaohil/team097_final/tree/strategy-core) |
| `equinox` | [README](variants/equinox/README.md) | [strategy-equinox](https://github.com/linxiaohil/team097_final/tree/strategy-equinox) |
| `expedition` | [README](variants/expedition/README.md) | [strategy-expedition](https://github.com/linxiaohil/team097_final/tree/strategy-expedition) |
| `hybrid` | [README](variants/hybrid/README.md) | — |
| `marker_camp` | [README](variants/marker_camp/README.md) | [strategy-marker_camp](https://github.com/linxiaohil/team097_final/tree/strategy-marker_camp) |
| `marker_denial` | [README](variants/marker_denial/README.md) | [strategy-marker_denial](https://github.com/linxiaohil/team097_final/tree/strategy-marker_denial) |
| `meridian` | [README](variants/meridian/README.md) | [strategy-meridian](https://github.com/linxiaohil/team097_final/tree/strategy-meridian) |
| `neural` | [README](variants/neural/README.md) | [strategy-neural](https://github.com/linxiaohil/team097_final/tree/strategy-neural) |
| `python_tactical` | [README](variants/python_tactical/README.md) | — |
| `random90` | [README](variants/random90/README.md) | — |
| `relay` | [README](variants/relay/README.md) | [strategy-relay](https://github.com/linxiaohil/team097_final/tree/strategy-relay) |
| `relay_guard` | [README](variants/relay_guard/README.md) | — |
| `relay_recall` | [README](variants/relay_recall/README.md) | [strategy-relay_recall](https://github.com/linxiaohil/team097_final/tree/strategy-relay_recall) |
| `reward` | [README](variants/reward/README.md) | — |
| `tempo` | [README](variants/tempo/README.md) | [strategy-tempo](https://github.com/linxiaohil/team097_final/tree/strategy-tempo) |
| `v2` | [README](variants/v2/README.md) | [strategy-v2](https://github.com/linxiaohil/team097_final/tree/strategy-v2) |
| `v3` | [README](variants/v3/README.md) | [strategy-v3](https://github.com/linxiaohil/team097_final/tree/strategy-v3) |
