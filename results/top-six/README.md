# 六个发布策略同图循环赛

参赛版本为 meridian、comet、relay、equinox、expedition 和 anneal。本轮使用赛前抽取的原 50 图清单中的前 40 张。每个种子同时固定地图和晶核序列，15 组对阵各打两个出生座位，共 1,200 局，每个策略与五个对手各交手 80 局。使用官方 HTTP 裁判，每局上限 600 回合、每次回合响应限时 200 毫秒。[种子清单](league.jsonl.seeds.json) · [逐局记录](league.jsonl) · [排行榜与逐对胜场](../../RANKINGS.md)

单局榜按每个策略在 400 局中的胜局数排序。换位对决先比较同图两局的胜局数，平局再按规则比较正常局总分、领先回合数和响应时间。为模拟三图六局的淘汰赛，每组对阵另按种子升序取连续三张图结算，共 13 场，余下 1 张图计入单局和换位成绩。比赛用随机地图，正式决赛地图由主办方选定。

## 复现

在决赛材料包的 `bots/team097_final` 目录下运行。前 343 局串行使用两个逻辑处理器，第 344 至 571 局使用两路并发和四个逻辑处理器，第 572 局起恢复串行和两个逻辑处理器。预编译始终串行，进程使用空闲优先级。下面的 PowerShell 命令使用最后一段的资源设置复现。中断后用相同输出路径再次运行即可续跑。

```powershell
pwsh -NoProfile -Command {
    $process = [Diagnostics.Process]::GetCurrentProcess()
    $process.PriorityClass = [Diagnostics.ProcessPriorityClass]::Idle
    $allowed = $process.ProcessorAffinity.ToInt64()
    $chosen = 0L
    $count = 0
    foreach ($i in 62..0) {
        $bit = 1L -shl $i
        if ($allowed -band $bit) {
            $chosen = $chosen -bor $bit
            $count++
            if ($count -eq 2) { break }
        }
    }
    $process.ProcessorAffinity = [IntPtr]$chosen
    $seeds = Get-Content -Raw results/top-six/league.jsonl.seeds.json | ConvertFrom-Json
    $bots = @('meridian','comet','relay','equinox','expedition','anneal')
    $pairs = @()
    for ($i = 0; $i -lt $bots.Count; $i++) {
        for ($j = $i + 1; $j -lt $bots.Count; $j++) {
            $pairs += @('--pair', $bots[$i], $bots[$j])
        }
    }
    python -B tools/matches.py @pairs --seeds $seeds --jobs 1 --build-jobs 1 --resume --out .bench/repeat-top-six.jsonl
    exit $LASTEXITCODE
}
```
