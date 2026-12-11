# dominion 决赛实验

从 territory 派生。开局按到对方校准区和三个晶核标记的地形距离给领土定价，争取先占以后可以安全出发和闭合的地块。第 175 回合后降低位置权重，接近终局回归真实分差。优先兑现持核闭合奖励。使用决赛 C++17 SDK，依赖同 anneal。材料包根目录运行 python -m engine bots/team097_final/.bench/candidates/dominion bots/team097_final/variants/anneal --stage finals --seed 4791201。
