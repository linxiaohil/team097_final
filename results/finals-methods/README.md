# 决赛候选比较

初赛正式提交版是 c12。决赛版 `c12`、`v3`、`b2`、`v2` 对应各自的初赛策略。此前合并这些策略的决赛改动，经 `adaptive` 演进到 v1.1.0 的 `adaptive_exposure`。本轮的退火和神经网络均从 v1.1.0 派生，显式奖励战术版 `reward` 从同源低预算版派生，`hybrid` 组合退火和显式奖励战术，`python_tactical` 按决赛规则独立重写。[初赛仓库](https://github.com/linxiaohil/team097) · [v1.1.0 搜索预算实验](../search-budget/README.md)

## 赛制与样本

预先抽取 6 张开发图和 51 张验收图。种子用 Python `random.Random(921208).sample(range(1100000,9900000),57)` 生成，前 6 个用于开发，余下 51 个用于验收。每张图双方换位各打一局，同图共用晶核位置序列，使用决赛地图和完整 HTTP 裁判。开发阶段以 v1.1.0 和决赛 c12 为对照，按较弱对阵的地图胜场、总地图胜场、单局胜场依次选候选。退火进入主验收，神经网络也在相同验收地图上单独确认。

每对策略各打 102 局。地图胜负按两局对决结算；按种子升序每三张图另结算一场六局对决，得到 17 场。整场依次比较胜局数、正常结束局总分、总领先回合和累计响应时间。Wilson 95% 区间以 51 张地图为样本单位。复用同一地图的对手行存在相关性，合计只作描述。赛事固定地图、其他晋级队和正式评测机仍需验证。

## 51 图验收

| 策略 | 对手 | 单局胜负 | 换位胜场 | 地图胜率 95% 区间 | 六局胜场 | 平均往返毫秒（策略 / 对手） |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| anneal | v1.1.0 adaptive_exposure | 59–43 | 31/51（60.8%） | 47.1%～73.0% | 11/17 | 14.630 / 7.929 |
| anneal | 决赛 c12 | 65–37 | 37/51（72.5%） | 59.1%～82.9% | 13/17 | 14.789 / 4.876 |
| anneal | 决赛 b2 | 72–30 | 36/51（70.6%） | 57.0%～81.3% | 16/17 | 14.799 / 4.621 |
| neural | v1.1.0 adaptive_exposure | 55–47 | 27/51（52.9%） | 39.5%～65.9% | 11/17 | 7.959 / 7.944 |
| neural | 决赛 c12 | 72–30 | 39/51（76.5%） | 63.2%～86.0% | 15/17 | 7.854 / 4.720 |
| neural | 决赛 b2 | 61–41 | 29/51（56.9%） | 43.3%～69.5% | 14/17 | 7.791 / 4.397 |
| v1.1.0 adaptive_exposure | 决赛 c12 | 71–31 | 36/51（70.6%） | 57.0%～81.3% | 14/17 | 7.295 / 4.141 |
| v1.1.0 adaptive_exposure | 决赛 b2 | 66–36 | 31/51（60.8%） | 47.1%～73.0% | 16/17 | 7.184 / 3.868 |

退火和神经网络的单局总胜数分别为 **196/306** 和 **188/306**，换位胜场分别为 **104/153** 和 **95/153**，六局胜场均为 **40/51**。退火三组分别有 29、21、24 张图打成 1∶1，均由总分决胜。退火局均每回合往返 14.74 毫秒，最慢 69.647 毫秒，各局 P99 的最大值 49.027 毫秒。神经网络全量验收平均 7.87 毫秒，最慢 47.630 毫秒。主验收、神经网络验收、基线同图对照和退火消融共 918 局，均打满 600 回合，双方零响应错误，零次超过 100 毫秒。正式时限为每次请求往返 200 毫秒，搜索阶段使用从 `act` 开始计时的软截止，SDK、HTTP 和后续判断也计入正式时限。[退火逐局](validation.jsonl) · [神经网络逐局](neural-validation.jsonl) · [基线逐局](baseline-validation.jsonl) · [消融逐局](anneal-ablation.jsonl)

## 退火与额外预算

用另一组构建标识在同一 51 张图上复测退火对 v1.1.0，102 局全部打满 600 回合，双方零响应错误。退火重现 59–43、31/51 张图、11/17 场六局对决，平均每次请求往返 13.970 毫秒，最慢 57.328 毫秒。同图复测用于检查构建与结果的一致性。[复测逐局](release-recheck.jsonl)

退火版对同为 90 毫秒软截止的 `random90` 赢 57/102 局、30/51 张图（58.8%，Wilson 区间 45.2%～71.2%），六局对决为 8/17。双方平均往返分别为 15.343 和 13.806 毫秒。这个对照包含不同搜索算法、候选次数和实际计算量，六局制方向与换位胜率也有分歧。下一轮可按前方轮廓带来的终局分差、接近对手时的截断风险以及晶核即将刷新或到期来分配搜索量，并用等耗时对照检验。

## 永久奖励与战术

决赛分数由领土面值和永久奖励组成。活着截断对手时，领先或同分奖励为 `min(40, 2L)`，回合开始时落后则为 `min(80, 4L)`，其中 `L` 为受害方在裁判结算时记录的轮廓长度。持核闭合额外获得新占格面值总和的 30% 向下取整。持核方被截断且截断方存活时，晶核随剩余时间易主。关键图形区面值为 3，对手领地转手还会同步压低对手分数。两步移动中的碰撞、截断与闭合顺序会改变能否兑现奖励。

退火 306 局共取得 436 次截断、18,802 赏金分和 73,584 持核闭合奖励分。其中对 v1.1.0 取得 146 次截断、6,676 赏金分及 21,860 持核闭合分，对手为 132 次、6,418 分和 19,146 分。这些是整场描述统计。奖励差与路线选择、晶核占有和局势共同变化。

| 开发候选 | 对 v1.1.0 单局 / 换位 | 对决赛 c12 单局 / 换位 |
| --- | ---: | ---: |
| anneal | 7/12 · 4/6 | 10/12 · 5/6 |
| neural | 6/12 · 3/6 | 7/12 · 4/6 |
| reward | 2/12 · 2/6 | 8/12 · 4/6 |
| hybrid | 4/12 · 1/6 | 8/12 · 4/6 |
| python_tactical | 2/12 · 0/6 | 2/12 · 1/6 |

`reward` 用近战分支估算真实赏金、夺核和闭合，`hybrid` 将其与退火组合。两者在开发集对 v1.1.0 的弱势表明全局提高奖励战术优先级仍需调整。下一步优先在双方近身、首步可能闭合或第二步可能截线时启用精确的双方一回合推演，结合随后数步的返家距离、永久分和丢核代价；验收继续以六局胜场为主，并记录战术分支的实际兑现率。[退火开发](anneal-dev.jsonl) · [神经网络开发](neural-dev.jsonl) · [奖励与 Python 开发](tactics-dev.jsonl) · [混合开发](hybrid-dev.jsonl)

## 神经网络与 Python

`neural` 用旧决赛回放预测对手下一条有效指令。12 项特征送入 8 个 ReLU 隐藏单元，候选方向的概率进入现有轮廓风险折价。训练用 4 个地图种子、48 局、56,129 样本，另外各用一张图选轮次和验证。离线验证的 14,111 个有效样本上，相比直行优先基线，准确率从 84.51% 升到 84.86%，对数损失从 0.52751 降到 0.48294。实战对 v1.1.0 的区间跨过 50%。常见直行情形占比较高，接下来可单独统计近战、转弯和持核状态，按对手留出验证，并尝试只用网络排序候选，再由裁判一致的战术模拟复核。[训练记录与回放清单](neural_training.json) · [网络策略与重训命令](../../variants/neural/README.md)

`python_tactical` 使用 SDK 支持的单数文件名 `bot.json`，内容为 `{"language":"python"}`。近战直接运行裁判的一回合结算，宏观路线使用束搜索。开发 24 局均无响应错误，平均每次请求约 4.16 毫秒，最慢 31.626 毫秒。对手同图胜率说明首先需要改善宏观闭环选择。Python 原型适合验证战术规则及搜索特征，现有 C++ 版本仍有更强的完整实战成绩。[Python 策略与启动命令](../../variants/python_tactical/README.md)

## 复现

发布源码复测先以 8 路留下 19 局有效结果。中断后将编译、运行的默认值与硬上限都改为 6，核对构建摘要后补完另 83 局。102 局均使用相同源码和种子；计时涵盖两种负载。主验收和同图复测各自单列。再次对已完成文件运行 `--resume`，文件 SHA-256 保持一致。

在决赛材料包的 `bots/team097_final` 下执行。最多并发编译 6 个策略，每个构建只开 1 个编译任务，同时最多运行 6 局。中断后使用原命令加 `--resume`，保留输出文件中与同一赛程和构建标识匹配的座位记录。耗时软截止会受评测机器负载影响。

```powershell
$seeds = (python -c "import random; print(*sorted(random.Random(921208).sample(range(1100000,9900000),57)[6:]))").Split(' ')
python -B tools/matches.py --pair anneal adaptive_exposure --pair anneal c12 --pair anneal b2 --seeds $seeds --build-jobs 6 --jobs 6 --out .bench/repeat-anneal.jsonl
python -B tools/matches.py --pair neural adaptive_exposure --pair neural c12 --pair neural b2 --seeds $seeds --build-jobs 6 --jobs 6 --out .bench/repeat-neural.jsonl
python -B tools/matches.py --pair anneal random90 --seeds $seeds --build-jobs 6 --jobs 6 --out .bench/repeat-ablation.jsonl
python -B tools/standings.py results/finals-methods/validation.jsonl --player anneal
python -B tools/standings.py results/finals-methods/neural-validation.jsonl --player neural
python -B tools/standings.py results/finals-methods/baseline-validation.jsonl --player adaptive_exposure
python -B tools/standings.py results/finals-methods/anneal-ablation.jsonl --player anneal
python -B tools/standings.py results/finals-methods/release-recheck.jsonl --player anneal
```
