# adaptive 决赛版 · 主动争核与限时收圈

平时按 v3 的 38 回合固定成本挑选大圈。持核期间或全局只剩 35 回合时，把固定成本降到 16。持核时长只剩 10 回合或更短时，再降到 8。这样可以让原本排在后面、能在晶核到期前完成的小圈进入首选。

## 决策依据

在预告和地面状态，使用 core 版的 14 回合限深搜索，比较争核绕路、可兑现的闭合收益和敌线拦截。模拟在每条指令开始时确定步数，走过地面晶核的当步可获闭合奖励，后续回合按新速度继续。持核跨过加速区仍只走两格。每回合用新观察替换对核心位置与双方轮廓的推演。

闭环估值用两次四邻域外部扩散，剔除缺陷、对手校准区和本轮没有落笔的旧无主空洞。持核额外奖励按实际新增面值乘 30% 后取整。切线按回合初的分差估算普通或逆风赏金，首回合枚举对手三个合法朝向，检查第一步、第二步碰撞和安全重启占格。策略执行第一条指令，下回合从裁判快照重新决策。

缩短周期可能损失大圈反夺地机会。对手提前收线、同时闭合抢走共有候选、或先取得地面晶核，都可能改变选路时的收益估计。

## 独立包与运行

将解压出的 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放在决赛材料包的 `bots/team097_final_adaptive/` 下。发布包的 `strategy.hpp` 已包含本版完整策略。需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。[本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-adaptive.zip)

从材料包根目录运行以下两局，与本地的初赛策略 `team097_c12` 交换出生点。

```powershell
python -m engine team097_final_adaptive team097_c12 --stage finals --seed 620
python -m engine team097_c12 team097_final_adaptive --stage finals --seed 620
```

本版由本队决赛策略 `core` 派生，SDK 与裁判由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛源码](https://github.com/linxiaohil/team097_final/tree/6f4a212f3b6b21587438c178a73979f250de97c6/variants/adaptive)

## 对战记录

在定版图 620、621、622 上，对 b2 为 6 胜 0 负，对 core 为 3 胜 3 负、总分多 618，对 tempo 为 3 胜 3 负、总分少 434。该版在独立验收前定为仓库根目录的提交版。随后六图串行验收 52 胜 20 负、六局整场 9 胜 3 负。对 c12 为 6 胜 6 负，对 b2 为 5 胜 7 负。 每张图的两局共用晶核位置序列。[调参局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/tuning.jsonl) · [定版局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/refinement.jsonl) · [验收与复现方法](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/README.md)
