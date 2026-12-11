# neural 决赛版

基于 adaptive_exposure，在 C++ 中内置 12 输入、8 个 ReLU 隐藏单元的小型神经网络。模型评估对手每个可行首指令，输入包括直行、领土归属、闭合、截断、两方轮廓长度、束斑距离、关键图形区、加速区和前方通行距离。候选分数经 softmax 转为方向概率，由最早到达搜索传递到新轮廓风险折价。首步避碰、现有轮廓保护及新轮廓的硬淘汰条件沿用 adaptive_exposure。

## 训练与验证

采用旧决赛裁判回放监督学习，标签为本回合对手实际有效方向。训练地图种子为 730、731、732、803，共 48 局、56,129 样本。种子 804 用于选择训练轮次，805 用于离线验证。805 的 14,111 个有效样本中，模型准确率为 84.86%，对数损失为 0.48294。直行优先基线分别为 84.51% 和 0.52751。训练样本来自既有内部 Bot 对局，未知对手上的方向预测与实战效果需通过独立地图评估。

初赛来源为 v3 的决赛适配，并结合初赛 c12、b2 的决赛迁移版。完整比赛推演仍沿用 adaptive_exposure 的动态晶核、闭合收益及搜索预算。训练和验证报告在决赛开发仓库中。[初赛仓库](https://github.com/linxiaohil/team097) · [决赛仓库](https://github.com/linxiaohil/team097_final)

## 使用

发布包含 `strategy.hpp`、`CMakeLists.txt`、`bot.json`、`README.md` 四个文件。将四个文件置于决赛材料包的 `bots/neural/` 下，由材料包的 C++17 SDK 构建。在线推理只使用 C++ 标准库，权重已固化，无需额外模型文件。材料包根目录可用以下命令对战。

```powershell
python -m engine neural team097_c12 --stage finals --seed 107688
```

从决赛开发仓库直接测试时，使用 `bots/team097_final/variants/neural` 作为 Bot 的路径。开发仓库可用 `tools/train_neural.py` 从原始决赛回放重训，使用 `tools/package_strategy.py` 导出独立提交包。
