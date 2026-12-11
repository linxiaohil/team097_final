# keystone 决赛实验策略

继承 expedition 的跨回合路线和晶核预告搜索。在评估几何闭环时，同时计入沿途新拾取晶核在闭合之后的剩余移动价值。逐候选按对手可到达标记的时间折价，超过第 600 回合的时间价值为零。不会为已经持有的晶核重复计入拾取收益。使用赛事 C++17 SDK，四文件可独立使用。在材料包根目录运行 python -m engine bots/team097_final/.bench/candidates/keystone bots/team097_final/variants/anneal --stage finals --seed 4791201。
