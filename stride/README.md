# stride 决赛开发版

继承 anneal 的搜索。用对方与我方轮廓的距离变化判断是否追击，按对手当前轮廓长度调整远期风险窗口，并扩大争核范围。每次只执行一条指令，重新观察后再决定是否返家。使用 C++17 和决赛 SDK。从材料包根目录运行 python -m engine bots/team097_final/.bench/candidates/stride bots/team097_final/variants/anneal --stage finals --seed 4791201。
