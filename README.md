# team097 决赛策略

**当前提交版为 adaptive（主动争核与限时收圈）。** 根目录的 `bot.json`、`CMakeLists.txt`、`strategy.hpp` 和本说明构成平台入口。根头文件选择 `variants/adaptive`，规划器在 `src/planner.hpp`。提交时保留完整仓库目录结构。[提交版策略说明](variants/adaptive/README.md)

六张调参后留出的随机图，每图换位，六种对手，共 72 局。提交版 **52 胜 20 负**，三图六局制 **9 胜 3 负**，双方零响应错误。四个决赛迁移版中，对 c12 为 6–6，对 v3 为 8–4，对 b2 为 5–7，对 v2 为 9–3。另两种陪练各为 12–0。正式固定地图尚未实测。[逐局结果、回放与复现命令](results/README.md)

## 策略入口

每个策略的独立下载包只包含 `strategy.hpp`、`bot.json`、`CMakeLists.txt` 和该版 `README.md`。发布包可放入决赛材料包单独构建。[adaptive 发布包](https://github.com/linxiaohil/team097_final/releases/download/v1.0.0/team097_final-v1.0.0.zip) · [各策略标签](https://github.com/linxiaohil/team097_final/tags)

| 版本 | 继承与打法 |
| --- | --- |
| [c12](variants/c12/README.md) | 初赛 c12，枚举四边闭环，寻找能安全落笔的长边。 |
| [v3](variants/v3/README.md) | 初赛 v3，根据对手侵入己方领地的轮廓面值决定拦截深度。 |
| [b2](variants/b2/README.md) | 初赛 b2，根据轮廓画出的移动步和对手行为估算暴露风险。 |
| [v2](variants/v2/README.md) | 初赛 v2，以大圈反夺地为主，保留短距离截线。 |
| [core](variants/core/README.md) | 从 v3 派生，同时比较争核、围地和截线。 |
| [tempo](variants/tempo/README.md) | 从 v3 派生，固定降低闭环成本，优先兑现较短路线。 |
| [adaptive](variants/adaptive/README.md) | 从 core 派生，持核、持核即将到期或终局时加快收圈。 |

## 决赛决策

回合从 SDK 的 `turn.finals` 读取晶核持有者、时长、预告坐标与倒计时。两步运动在起步时确定，分别检查中间格和落点。初赛按领地周长扣分的估价已移除。现在按新增领地的面值估算闭环，持核时另加取整后的 30% 奖励。截线收益包含普通或逆风赏金和可能的晶核易主。

提交版在预告或落地时搜索最多 14 回合的争核路线，也检查当前轮廓的安全返程余量。常态闭环的固定成本为 38。持核或全局只剩 35 回合时降到 16，持核不超过 10 回合时降到 8。每回合根据裁判局面重算，对手抢先收线或双方同时闭合时，实际收益可能偏离规划值。

## 使用

把完整仓库放在材料包的 `bots/team097_final`。本地需要 Python 3.9+、CMake 3.16+ 和 C++17 编译器。Windows 使用 MinGW 时还需在 PATH 中提供 `g++` 和 `mingw32-make`。平台按照材料包约定构建 `master` 分支。以下命令在材料包根目录运行，`team097_c12` 是材料包中保留的初赛原版，第三条使用同仓库的决赛版 b2。

```powershell
python -m engine team097_final team097_c12 --stage finals --seed 730
python -m engine team097_c12 team097_final --stage finals --seed 730
python -m engine team097_final bots/team097_final/variants/b2 --stage finals --seed 730
```

官方命令将单局保存至材料包的 `replays/`，本地可用 `index.html` 查看。策略使用 C++ 标准库，由本队初赛的闭环搜索与拦截源码迁移而来，裁判和 SDK 由赛事材料包提供。[初赛仓库](https://github.com/linxiaohil/team097)

在开发仓库根目录运行 `python -B tools/package_strategy.py c12 .bench/export/c12` 可从当前提交导出四文件目录。将 `c12` 换成其他策略名即可导出对应版本。
