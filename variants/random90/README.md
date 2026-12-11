# random90 决赛预算对照

本版沿用 v1.1.0 的随机变异和局部改进规则。随机搜索最多 18500 次，自 act 起算的截止为 90 毫秒。它与退火版共享候选和评估基线，用于区分搜索方式与计算量。两者的实际耗时可能不同，分别从裁判记录读取。初赛来源为 v3、c12 与 b2 的决赛派生版。

需要 Python 3.9+、CMake 3.16+ 和 C++17。材料包根目录运行 `python -m engine bots/team097_final/variants/random90 bots/team097_final/variants/anneal --stage finals --seed 8977389`。完整决策代码可用仓库打包工具导出到独立的四文件目录。
