# core 决赛版 · 主动争核

沿用 v3 的领地内拦截和大圈反夺地。晶核进入预告或落地后，从当前坐标和朝向搜索最多 14 回合，寻找刷新前一回合恰好落在标记点、或刷新后任一步经过标记点的路线。

## 决策依据

搜索以完整指令为边，保留可扫到的中间格。它会估算当前外露轮廓最早何时被截断、预估返程是否超过 4 回合，以及对手到点时间。把可用持核时长与走去、走回的时间合并估值，值得改道时才前往标记点。能获得高额赏金的及时截断仍可取得更高优先级。

闭环估值用两次四邻域外部扩散，剔除缺陷、对手校准区和本轮没有落笔的旧无主空洞。持核额外奖励按实际新增面值乘 30% 后取整。切线按回合初的分差估算普通或逆风赏金，首回合枚举对手三个合法朝向，检查第一步、第二步碰撞和安全重启占格。策略执行第一条指令，下回合从裁判快照重新决策。

争核搜索对每个落点和朝向只保留一次访问，绕圈等待刷新和相同落点的更安全来路可能被漏掉。返程余量按距离估算，实际对手也可能先拾取。

## 独立包与运行

将解压出的 `bot.json`、`CMakeLists.txt`、`README.md` 和 `strategy.hpp` 放在决赛材料包的 `bots/team097_final_core/` 下。发布包的 `strategy.hpp` 已包含本版完整策略。需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时将 `g++` 和 `mingw32-make` 加入 PATH。[本版 ZIP](https://github.com/linxiaohil/team097_final/archive/refs/tags/strategy-core.zip)

从材料包根目录运行以下两局，与本地的初赛策略 `team097_c12` 交换出生点。

```powershell
python -m engine team097_final_core team097_c12 --stage finals --seed 510
python -m engine team097_c12 team097_final_core --stage finals --seed 510
```

本版由本队决赛策略 `v3` 派生，SDK 与裁判由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛源码](https://github.com/linxiaohil/team097_final/tree/6f4a212f3b6b21587438c178a73979f250de97c6/variants/core)

## 对战记录

在调参图 510、511、512 上，对 v3 和 b2 均为 4 胜 2 负，对 tempo 为 3 胜 3 负，总分多 1848 分。下一轮 620、621、622 上，对 adaptive 为 3 胜 3 负，总分少 618 分。 每张图的两局共用晶核位置序列。[调参局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/tuning.jsonl) · [定版局](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/refinement.jsonl) · [验收与复现方法](https://github.com/linxiaohil/team097_final/blob/6f4a212f3b6b21587438c178a73979f250de97c6/results/README.md)
