# python_tactical 决赛策略

使用 Python SDK 独立实现的战术对照版。双方接近、任一方可能踩中轮廓、本方可能闭合、拾取晶核、对手即将复活或最后一回合时，从当前 SDK 快照出发枚举双方方向，由官方裁判结算同一回合。评估读取真实分差、双方生存和晶核易主结果。最坏应对占 80%，所有应对的平均收益占 20%。末回合提高实际胜负的权重。

宏观搜索在剩余回合允许时最多预看 24 回合，每层保留 27 个状态。路线考虑禁止掉头、起步加速、持核双步、旧轮廓和本路线重叠。先按轮廓大小、返程距离和敌方接近程度筛选，然后对各方向最多五条闭环进行位图扩散，估算包围面积、关键区、夺取对手领地的分差及持核闭合奖励。宏观搜索逐层检查从 `act` 起算的 36 毫秒软截止。一回合裁判模拟、最后的闭合复核和 SDK 往返仍计入官方 200 毫秒时限。长期预测使用简化对手距离模型。

本版源于决赛规则，初赛没有对应的 Python 版本。运行需要带 Python SDK 的官方决赛材料包和 Python 3.10+。`requirements.txt` 无第三方依赖。提交目录包含 `bot.json`、`strategy.py`、`requirements.txt`、`README.md` 四个文件。

```powershell
python -B -m engine bots/team097_final/variants/python_tactical bots/team097_final/variants/adaptive_exposure --stage finals --seed 107688
```
