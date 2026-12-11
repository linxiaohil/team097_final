# hybrid 决赛策略

将 anneal 的模拟退火与 reward 的战术选择放到同一回合。先生成退火闭环，再比较截断、争核及当前可兑现的闭合收益，持核和终盘时缩短收圈周期。初赛来源为 v3、c12、b2 的决赛迁移版，经 adaptive_exposure 演进。公告中的逆风赏金与持核闭合加成按裁判参数估算。软截止为自 act 开始 90 毫秒，较远截断和对手应对使用近似。

需要 Python 3.9+、CMake 3.16+ 和 C++17。从决赛材料包根目录运行 `python -m engine bots/team097_final/variants/hybrid bots/team097_final/variants/c12 --stage finals --seed 8977389`。发布包的 strategy.hpp 可与提供的 SDK 独立编译，包含 bot.json、CMakeLists.txt、README.md 和 strategy.hpp。
