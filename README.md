# team097 决赛策略

本仓库是决赛 C++17 提交目录。四个策略共用决赛移动、闭合与赏金计算，各自保留初赛的选路方式。首轮验证使用 3 张同图换位的决赛地图，24 局中迁移版合计胜 22 局，另有 36 局四版循环赛。

| 策略 | 主要打法 | 对本队初赛同名版本 |
| --- | --- | --- |
| [c12](variants/c12/README.md) | 确定性四边闭环 | 6 胜 0 负 |
| [v3](variants/v3/README.md) | 防守领地边界，等待切线 | 6 胜 0 负 |
| [b2](variants/b2/README.md) | 按轮廓暴露时间和对手行为承担风险 | 6 胜 0 负 |
| [v2](variants/v2/README.md) | 大圈反夺地 | 4 胜 2 负 |

## 使用

将仓库放入决赛材料包的 `bots/team097_final`。需要 Python 3.9+、CMake 3.16+ 和 C++17 工具链。从材料包根目录运行本地裁判，每局最多 600 回合。初版根入口使用 c12。

```powershell
python -m engine team097_final team097_c12 --stage finals --seed 401
```

各版本的 README 包含设计、局限、复现命令和代码来源。本队初赛代码是四版的共同来源，裁判和 SDK 由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097)
