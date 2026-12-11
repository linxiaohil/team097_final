# adaptive 决赛版 · 主动争核与限时收圈

平时按 v3 的 38 回合固定成本挑选大圈。持核期间或全局只剩 35 回合时，把固定成本降到 16。持核时长只剩 10 回合或更短时，再降到 8。这样可以让原本排在后面、能在晶核到期前完成的小圈进入首选。

## 决策依据

在预告和地面状态，使用 core 版的 14 回合限深搜索，比较争核绕路、可兑现的闭合收益和敌线拦截。模拟在每条指令开始时确定步数，走过地面晶核的当步可获闭合奖励，后续回合按新速度继续。持核跨过加速区仍只走两格。每回合用新观察替换对核心位置与双方轮廓的推演。

闭环估值用两次四邻域外部扩散，剔除缺陷、对手校准区和本轮没有落笔的旧无主空洞。持核额外奖励按实际新增面值乘 30% 后取整。切线按回合初的分差估算普通或逆风赏金，首回合枚举对手三个合法朝向，检查第一步、第二步碰撞和安全重启占格。策略执行第一条指令，下回合从裁判快照重新决策。

缩短周期可能损失大圈反夺地机会。对手提前收线、同时闭合抢走共有候选、或先取得地面晶核，都可能改变选路时的收益估计。

## 构建和运行

将完整仓库检出至决赛材料包的 `bots/team097_final`。需要 Python 3.9+、CMake 3.16+ 和 C++17 工具链。Windows 的 MinGW 需要 `g++` 和 `mingw32-make`。从材料包根目录执行以下两局即可在同一地图上互换出生点。

```powershell
python -m engine bots/team097_final/variants/adaptive bots/team097_final/variants/core --stage finals --seed 620
python -m engine bots/team097_final/variants/core bots/team097_final/variants/adaptive --stage finals --seed 620
```

`bot.json`、`CMakeLists.txt` 和 `strategy.hpp` 是该目录的构建入口，编译还会读取同仓库的 [规划器](../../src/planner.hpp)。本版由本队的 [core](../core/README.md) 派生，SDK 与裁判由赛事提供。策略仅使用 C++ 标准库。[初赛代码来源](https://github.com/linxiaohil/team097)

## 对战记录

在定版图 620、621、622 上，对 b2 为 6 胜 0 负，对 core 为 3 胜 3 负、总分多 618，对 tempo 为 3 胜 3 负、总分少 434。该版在独立验收前定为仓库根目录的提交版。随后六图串行验收 52 胜 20 负、六局整场 9 胜 3 负。对 c12 为 6 胜 6 负，对 b2 为 5 胜 7 负。 每张图的两局共用晶核位置序列。[调参局](../../results/tuning.jsonl) · [定版局](../../results/refinement.jsonl) · [验收与复现方法](../../results/README.md)
