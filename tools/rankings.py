"""Generate the reproducible finals ranking from checked-in referee results."""
import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
from itertools import combinations, product
import json
from pathlib import Path
from random import Random
import re

from standings import NORMAL, decision, wilson95

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / 'results'
RANKINGS = ROOT / 'RANKINGS.md'
PUBLISHED = (
    'adaptive', 'adaptive_exposure', 'adaptive_exposure_fast', 'b2', 'c12',
    'core', 'tempo', 'v2', 'v3', 'anneal', 'neural', 'expedition',
    'relay', 'comet', 'meridian', 'equinox', 'confluence', 'confluence_v2', 'confluence_v3',
    'relay_recall', 'marker_camp', 'marker_denial',
)
SUBMISSION = {'ec188d5cae6244d9': 'adaptive'}
BUDGET_SEEDS = Random(971211).sample(range(100_000, 999_999), 57)
METHOD_SEEDS = Random(921208).sample(range(1_100_000, 9_900_000), 57)
METHOD_ANCHORS = ('adaptive_exposure', 'c12', 'b2')
CHAMPIONSHIP_ANCHORS = ('anneal', 'neural', 'adaptive_exposure')
EXTENDED_ANCHORS = {
    'anneal': '779bebf344c16cb0',
    'neural': 'f68d40b0b384e73a',
    'adaptive_exposure': 'feb373899b530aed',
}
COMET_BUILD = 'a3cb64a06b645a60'
MERIDIAN_BUILD = '6bfb97ad1481c920'
TOP_SIX_BUILDS = {
    'anneal': EXTENDED_ANCHORS['anneal'],
    'comet': COMET_BUILD,
    'equinox': '34e3e08c8ad115bc',
    'expedition': 'd6814baee042b05c',
    'meridian': MERIDIAN_BUILD,
    'relay': 'dd43a8b9bbc54be5',
}
CHAMPIONSHIP_LADDER_SEEDS = range(67_203_141, 67_203_147)
CHAMPIONSHIP_VALIDATION_SEEDS = Random(34211127).sample(range(30_000_000, 67_000_000), 51)
SECOND_VALIDATION_SEEDS = Random(73221690).sample(range(81_000_000, 90_000_000), 51)


@dataclass(frozen=True, order=True)
class Build:
    name: str
    digest: str

    @property
    def label(self):
        alias = '（submission）' if self.name == 'submission' and self.digest in SUBMISSION else ''
        return f'`{SUBMISSION.get(self.digest, self.name) if alias else self.name}`{alias} `{self.digest[:8]}`'


@dataclass
class Series:
    path: Path
    sides: tuple
    pairs: list

    def totals(self, player):
        games = [game for pair in self.pairs for game in pair]
        singles = Counter(
            'win' if game['winner'] == game['players'].index(player.name)
            else 'loss' if game['winner'] in (0, 1) else game['reason']
            for game in games
        )
        maps = Counter(decision(pair, player.name)[0] for pair in self.pairs)
        six = Counter(decision(games[i:i + 6], player.name)[0] for i in range(0, len(games) - 5, 6))
        return singles, maps, six

    def scores(self, player):
        own = other = 0
        for game in (game for pair in self.pairs for game in pair):
            if game['reason'] in NORMAL:
                seat = game['players'].index(player.name)
                own += game['score'][seat]
                other += game['score'][1 - seat]
        return own, other


def read_series(path, expected, *, frozen=None):
    groups = defaultdict(lambda: defaultdict(list))
    if not path.is_file():
        return [], 0
    content = path.read_bytes()
    lines = content.splitlines()
    for number, line in enumerate(lines, 1):
        if not line.strip():
            continue
        try:
            row = json.loads(line)
        except json.JSONDecodeError:
            if number == len(lines) and not content.endswith(b'\n'):
                continue
            raise
        if any(row.get(key, 'finals') != 'finals' for key in ('stage', 'ruleset')):
            raise ValueError(f'{path}:{number}: expected finals rules')
        names, digests = row['players'], row['builds']
        if len(names) != 2 or names[0] == names[1] or len(digests) != 2:
            raise ValueError(f'{path}:{number}: invalid seats or builds')
        if any(not re.fullmatch(r'[a-zA-Z0-9_.-]+', name) for name in names) or any(
            not re.fullmatch(r'[0-9a-f]{16}', digest) for digest in digests
        ):
            raise ValueError(f'{path}:{number}: invalid player or build identifier')
        seed = row['seed']
        if seed not in expected or row['core_seed'] != seed:
            raise ValueError(f'{path}:{number}: seed outside the declared protocol')
        pair = tuple(sorted(Build(name, digest) for name, digest in zip(names, digests)))
        if frozen is not None and (
            pair not in frozen or type(seed) is not int or type(row['core_seed']) is not int
            or row.get('map_id') is not None or row.get('map_sha256') is not None
        ):
            raise ValueError(f'{path}:{number}: expected a frozen random-map matchup')
        if any(game['players'] == names for game in groups[pair][seed]):
            raise ValueError(f'{path}:{number}: duplicate seats for seed {seed}')
        groups[pair][seed].append(row)
    complete = [
        Series(path, sides, [pairs[seed] for seed in sorted(expected)])
        for sides, pairs in sorted(groups.items())
        if set(pairs) == expected and all(len(pair) == 2 for pair in pairs.values())
    ]
    return complete, len(groups) - len(complete)


def record(totals):
    wins, losses = totals['win'], totals['loss']
    count = sum(totals.values())
    if not count:
        return '—'
    outstanding = count - wins - losses
    return f'{wins}/{count}' + (f'（负 {losses}，未定或双败 {outstanding}）' if outstanding else '')


def raw_rows(series):
    rows = []
    for group in series:
        player, opponent = group.sides
        outcomes = ' | '.join(record(totals) for totals in group.totals(player))
        path = group.path.relative_to(ROOT).as_posix()
        rows.append(f'| {player.label} | {opponent.label} | {outcomes} | [{group.path.stem}]({path}) |')
    return rows


def comparison(series, challengers, anchors):
    by_challenger = defaultdict(lambda: defaultdict(list))
    for group in series:
        for challenger, opponent in (group.sides, group.sides[::-1]):
            if challenger.name in challengers and opponent.name in anchors:
                by_challenger[challenger][opponent.name].append((opponent, group))
    cohorts = defaultdict(list)
    for challenger, matchups in sorted(by_challenger.items()):
        if set(matchups) != set(anchors):
            continue
        for schedule in product(*(matchups[name] for name in anchors)):
            signature = tuple(opponent for opponent, _ in schedule)
            results = [group.totals(challenger) for _, group in schedule]
            map_wins = [maps['win'] for _, maps, _ in results]
            key = min(map_wins), sum(map_wins), sum(singles['win'] for singles, _, _ in results)
            cohorts[signature].append((key, challenger, results))
    lines = []
    for signature, players in sorted(cohorts.items()):
        lines += ['', '共同对手构建为 ' + '、'.join(build.label for build in signature) + '。', '',
                  '| 名次 | 候选构建 | ' + ' | '.join(anchors) + ' | 合计 |',
                  '| ---: | --- | ' + ' | '.join('---:' for _ in range(len(anchors) + 1)) + ' |']
        old_key = None
        for position, (key, player, outcomes) in enumerate(sorted(players, key=lambda row: row[0], reverse=True), 1):
            if key != old_key:
                rank, old_key = position, key
            per_opponent = [' · '.join(record(tally) for tally in result) for result in outcomes]
            total = ' · '.join(record(sum(parts, Counter())) for parts in zip(*outcomes))
            lines.append('| ' + ' | '.join([str(rank), player.label, *per_opponent, total]) + ' |')
    return lines or ['', '尚无完成完整共同对手验收的构建。']


def championship_match_row(group, player, opponent):
    singles, maps, six = group.totals(player)
    wins, count = maps['win'], sum(maps.values())
    low, high = wilson95(wins, count)
    own_score, other_score = group.scores(player)
    source = group.path.relative_to(ROOT).as_posix()
    return (f'| {player.label} | {opponent.label} | {record(singles)} | {record(maps)}（{wins / count:.1%}）'
            f' | {low:.1%}～{high:.1%} | {record(six)} | {own_score:,}–{other_score:,}'
            f' | [{group.path.stem}]({source}) |')


CHAMPIONSHIP_MATCH_HEADER = [
    '| 统计一方 | 对手 | 单局胜场 | 换位地图胜场 | 地图胜率 95% 区间 | 六局胜场 | 正常局总比分 | 记录 |',
    '| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |',
]


def championship_ladder(anchors, challengers, pending, label, *,
                        schedule='每对使用种子 67203141～67203146，同图换位共 12 局，分为两场六局制。'):
    lines = [
        f'### {label}', '',
        '三位基线和冻结候选两两交手。' + schedule +
        '全循环按六局胜数、换位地图胜数、单局胜数、正常局净分排序。'
        '相同排名键并列。地图胜率区间按单张地图计算。', '',
    ]
    if pending:
        lines += [f'另有 {pending} 组对阵正在收集完整换位结果。', '']
    challenger_builds = {
        player for group in challengers for player in group.sides if player.name not in CHAMPIONSHIP_ANCHORS
    }
    anchor_pairs = {frozenset(pair) for pair in combinations(CHAMPIONSHIP_ANCHORS, 2)}
    complete = False
    for candidate in sorted(challenger_builds):
        matches = [
            group for group in anchors if frozenset(player.name for player in group.sides) in anchor_pairs
        ] + [
            group for group in challengers if candidate in group.sides
            and any(player.name in CHAMPIONSHIP_ANCHORS for player in group.sides)
        ]
        builds = {player for group in matches for player in group.sides}
        actual = {frozenset(group.sides) for group in matches}
        if len(builds) != 4 or len(matches) != 6 or actual != {frozenset(pair) for pair in combinations(builds, 2)}:
            continue
        complete = True
        lines += [f'#### {candidate.label} 所在循环', '',
                  '| 名次 | 策略构建 | 六局胜场 | 换位地图胜场 | 单局胜场 | 正常局总得分 | 正常局净分 |',
                  '| ---: | --- | ---: | ---: | ---: | ---: | ---: |']
        standings = []
        for player in sorted(builds):
            player_matches = [group for group in matches if player in group.sides]
            singles, maps, six = (
                sum(counters, Counter()) for counters in zip(*(group.totals(player) for group in player_matches))
            )
            own_score, other_score = map(sum, zip(*(group.scores(player) for group in player_matches)))
            key = six['win'], maps['win'], singles['win'], own_score - other_score
            standings.append((key, player, six, maps, singles, own_score))
        previous_key = None
        for position, row in enumerate(sorted(standings, key=lambda entry: entry[0], reverse=True), 1):
            key, player, six, maps, singles, own_score = row
            if key != previous_key:
                rank, previous_key = position, key
            lines.append(f'| {rank} | {player.label} | {record(six)} | {record(maps)} | {record(singles)}'
                         f' | {own_score:,} | {key[-1]:+,} |')
        lines += ['', *CHAMPIONSHIP_MATCH_HEADER]
        for group in sorted(matches, key=lambda item: item.sides):
            first, second = group.sides
            if second == candidate:
                first, second = second, first
            lines.append(championship_match_row(group, first, second))
        lines.append('')
    if not complete:
        lines.append('等待同一组构建完成六个两两对阵后生成名次。')
        if anchors or challengers:
            lines += ['', *CHAMPIONSHIP_MATCH_HEADER]
            lines.extend(championship_match_row(group, *group.sides) for group in anchors + challengers)
    return lines


def championship_validation(series, pending, label):
    lines = [
        f'### {label}', '',
        '每组对阵使用 51 张预先抽取的地图，均同图交换出生点。单局与六局制结果一并列出。'
        '每个对手均须至少赢 82/102 单局和 41/51 张换位地图，两种实测比例均超过 80%。'
        '区间为按地图计算的 Wilson 95% 区间。', '',
    ]
    by_candidate = defaultdict(list)
    for group in series:
        first, second = group.sides
        if first.name in CHAMPIONSHIP_ANCHORS:
            first, second = second, first
        if first.name not in CHAMPIONSHIP_ANCHORS and second.name in CHAMPIONSHIP_ANCHORS:
            by_candidate[first].append((second, group))
    if pending:
        lines += [f'另有 {pending} 组对阵正在收集完整换位结果。', '']
    if not by_candidate:
        return lines + ['暂无完整验收对阵。']
    for player, matchups in sorted(by_candidate.items()):
        lines += [f'#### {player.label}', '', *CHAMPIONSHIP_MATCH_HEADER]
        for opponent, group in sorted(matchups, key=lambda item: item[0]):
            lines.append(championship_match_row(group, player, opponent))
        if {opponent.name for opponent, _ in matchups} != set(CHAMPIONSHIP_ANCHORS):
            status = '等待三个对手完成全部换位结果。'
        elif len(matchups) != len(CHAMPIONSHIP_ANCHORS):
            status = '已记录多个对手构建，请按固定的三个对手构建核对门槛。'
        else:
            totals = [group.totals(player) for _, group in matchups]
            passed = all(singles['win'] >= 82 and maps['win'] >= 41 for singles, maps, _ in totals)
            status = '三个对手均超过 80% 门槛。' if passed else '尚未达到三个对手各超过 80% 的门槛。'
        lines += ['', status, '']
    return lines


def read_frozen_seeds(path, count):
    manifest = path.with_suffix('.jsonl.seeds.json')
    if not manifest.is_file():
        raise ValueError(f'{path}: missing frozen seed schedule')
    seeds = json.loads(manifest.read_text(encoding='utf-8'))
    if (not isinstance(seeds, list) or len(seeds) != count
            or any(type(seed) is not int or not 0 <= seed < 2**31 for seed in seeds)
            or len(set(seeds)) != count):
        raise ValueError(f'{manifest}: expected {count} distinct random seeds')
    return set(seeds), manifest


def extended_results(challenger, count):
    directory = RESULTS / 'championship'
    path = directory / f'{challenger.name}-{count}.jsonl'
    if not path.exists() and not path.with_suffix('.jsonl.seeds.json').exists():
        return [], None
    seeds, manifest = read_frozen_seeds(path, count)
    frozen = {
        tuple(sorted((challenger, Build(anchor, digest))))
        for anchor, digest in EXTENDED_ANCHORS.items()
    }
    groups, _ = read_series(path, seeds, frozen=frozen)
    return groups, manifest


def meridian_50_ladder(challengers, manifest):
    if manifest is None:
        return []
    seeds, _ = read_frozen_seeds(RESULTS / 'championship' / 'meridian-50.jsonl', 50)
    frozen = set(combinations(sorted(Build(name, digest)
                                     for name, digest in EXTENDED_ANCHORS.items()), 2))
    anchors, _ = read_series(RESULTS / 'championship' / 'meridian-ladder-anchors-50.jsonl',
                             seeds, frozen=frozen)
    return championship_ladder(
        anchors, challengers, 6 - len(anchors) - len(challengers), '扩展轮 · 50 张预先冻结随机图',
        schedule=f'六对共用 [meridian 冻结种子清单]({manifest.relative_to(ROOT).as_posix()})。'
        '每对 50 张地图、100 局同图换位。按种子升序每三张图组成一场六局制，共 16 场。'
        '余下两张图计入地图与单局统计。每名策略在全循环的统计分母为 48 场六局制、150 张换位地图和 300 局。'
    )


def extended_validation(challenger, count, series, manifest):
    if manifest is None:
        return []
    single_goal, map_goal = 8 * count // 5 + 1, 4 * count // 5 + 1
    lines = [
        f'### 扩展验收 · {challenger.name} · {count} 张预先冻结随机图', '',
        f'对三个固定构建分别进行 {count} 张地图、{2 * count} 局同图换位。'
        f'每名对手均须至少赢 {single_goal}/{2 * count} 单局和 {map_goal}/{count} 张换位地图，'
        '两项实测胜率均严格超过 80%。'
        f'六局制只统计每三张图组成的 {count // 3} 场，剩余两张计入单局与地图统计。'
        '区间为按地图计算的 Wilson 95% 区间。', '',
        f'[冻结种子清单]({manifest.relative_to(ROOT).as_posix()})', '',
    ]
    pending = len(EXTENDED_ANCHORS) - len(series)
    if pending:
        lines += [f'另有 {pending} 组对阵尚未完成全部同图换位。', '']
    if not series:
        return lines + ['暂无完整验收对阵。']
    lines += [f'#### {challenger.label}', '', *CHAMPIONSHIP_MATCH_HEADER]
    for group in series:
        opponent = next(build for build in group.sides if build != challenger)
        lines.append(championship_match_row(group, challenger, opponent))
    if pending:
        status = '等待三个对手完成全部换位结果。'
    else:
        totals = [group.totals(challenger) for group in series]
        passed = all(singles['win'] >= single_goal and maps['win'] >= map_goal for singles, maps, _ in totals)
        status = '三个对手均超过 80% 门槛。' if passed else '尚未达到三个对手各超过 80% 的门槛。'
    return lines + ['', status, '']


def confluence_results():
    directory = RESULTS / 'fusion'
    seeds, _ = read_frozen_seeds(directory / 'confluence-40.jsonl', 40)
    opponents = [Build(name, TOP_SIX_BUILDS[name]) for name in ('relay', 'meridian', 'comet')]
    candidates = [Build('confluence', 'df592507597d4d3a'), Build('confluence_v2', 'f2be2e9804f0af9a'),
                  Build('confluence_v3', 'cccf11482910a943')]
    lines = ['## 合流对六强赛前三名', '',
             '各版使用同一批 40 张地图、相同晶核种子和座位，与三名对手各打 80 局。'
             '按种子升序每三图结算一场六局制，余下一图计入单局和换位成绩。'
             '后续迭代复用开发地图。[迭代分析](results/fusion/README.md)', '', *CHAMPIONSHIP_MATCH_HEADER]
    for candidate in candidates:
        frozen = {tuple(sorted((candidate, opponent))) for opponent in opponents}
        groups, _ = read_series(directory / f'{candidate.name}-40.jsonl', seeds, frozen=frozen)
        if len(groups) != len(frozen):
            raise ValueError(f'{candidate.name}: missing scheduled games')
        by_opponent = {next(side for side in group.sides if side != candidate): group for group in groups}
        lines.extend(championship_match_row(by_opponent[other], candidate, other) for other in opponents)
    return lines + ['']


def marker_league():
    directory = RESULTS / 'marker-control'
    seeds, _ = read_frozen_seeds(RESULTS / 'fusion' / 'confluence-40.jsonl', 40)
    camp = Build('marker_camp', '81dedb6578f0a7b8')
    denial = Build('marker_denial', '735c33e16d50c17d')
    relay = Build('relay', TOP_SIX_BUILDS['relay'])
    games = []
    for filename, pairings in [('random40.jsonl', [(camp, relay), (camp, denial)]),
                               ('control40.jsonl', [(denial, relay)])]:
        frozen = {tuple(sorted(pair)) for pair in pairings}
        series, partial = read_series(directory / filename, seeds, frozen=frozen)
        if partial or len(series) != len(frozen):
            raise ValueError(f'{filename}: incomplete marker-control schedule')
        games.extend(series)
    lines = ['## 守点与反制三方循环', '',
             '三方在 40 张共同随机地图上换位，共 240 局。按种子升序每三图结算一场六局制。'
             '排名依次比较六局制、换位、单局胜场与净分。[实验报告及手绘图结果](results/marker-control/README.md)', '',
             '| 名次 | 策略 | 六局制 | 换位 | 单局 | 净分 |',
             '| ---: | --- | ---: | ---: | ---: | ---: |']
    totals = {}
    for player in (camp, denial, relay):
        matches = [series for series in games if player in series.sides]
        wins = [sum(tally['win'] for tally in tallies) for tallies in zip(*(s.totals(player) for s in matches))]
        net = sum(own - other for own, other in (s.scores(player) for s in matches))
        totals[player] = (wins[2], wins[1], wins[0], net)
    previous = None
    for index, (player, key) in enumerate(sorted(totals.items(), key=lambda item: item[1], reverse=True), 1):
        if key != previous:
            rank, previous = index, key
        lines.append(f'| {rank} | {player.label} | {key[0]}/26 | {key[1]}/80 | {key[2]}/160 | {key[3]:+,} |')
    lines.extend(['', *CHAMPIONSHIP_MATCH_HEADER])
    for series in games:
        lines.append(championship_match_row(series, *series.sides))
    return lines + ['']


def handdrawn_league():
    directory = RESULTS / 'handdrawn'
    builds = {**TOP_SIX_BUILDS, 'confluence_v3': 'cccf11482910a943'}
    maps = {
        'custom01': 'cdb1081a32f42ff8ad0c3a63072f9f22f182ccc08491919dca14d4cc9c82cc5a',
        'custom02': '2bd5dfc711e074483d78539495fa7192675d4eaa82180e192c0cbd0bef79ce7d',
    }
    singles, map_wins, margin, head_to_head = Counter(), Counter(), Counter(), Counter()
    lines = ['## 七策略手绘图循环榜', '',
             '七个固定构建在 custom01、custom02 上两两换位，晶核种子均为 1。每个策略打 24 局、12 组换位对决。'
             '先按换位胜场排序，平手依次按单局胜场和正常局净分排序。', '']
    for board, digest in maps.items():
        games = {}
        for suffix in ('', '-peers'):
            path = directory / f'{board}{suffix}.jsonl'
            for row in map(json.loads, path.read_text(encoding='utf-8').splitlines()):
                seats = tuple(row['players'])
                if (len(seats) != 2 or seats[0] == seats[1] or seats in games
                        or row['builds'] != [builds[name] for name in seats]
                        or row['map_id'] != board or row['map_sha256'] != digest
                        or row['seed'] != 1 or row['core_seed'] != 1):
                    raise ValueError(f'{path}: unexpected seats, builds, map or seed')
                games[seats] = row
        for a, b in combinations(builds, 2):
            pair = [games[a, b], games[b, a]]
            for player, other in ((a, b), (b, a)):
                map_wins[player, board] += decision(pair, player)[0] == 'win'
                for game in pair:
                    side = game['players'].index(player)
                    won = game['winner'] == side
                    singles[player] += won
                    head_to_head[player, other] += won
                    if game['reason'] in NORMAL:
                        margin[player] += game['score'][side] - game['score'][1 - side]

    def key(player):
        return sum(map_wins[player, board] for board in maps), singles[player], margin[player]

    ordered = sorted(builds, key=key, reverse=True)
    lines.extend(['| 名次 | 策略 | custom01 换位胜场 | custom02 换位胜场 | 换位合计 | 单局胜场 | 单局胜率 | 净分 |',
                  '| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |'])
    previous = None
    for i, player in enumerate(ordered, 1):
        result = key(player)
        if result != previous:
            rank, previous = i, result
        lines.append(f'| {rank} | {player} | {map_wins[player, "custom01"]}/6 | {map_wins[player, "custom02"]}/6 | '
                     f'{result[0]}/12 | {singles[player]}/24 | {singles[player] / 24:.1%} | {margin[player]:+,} |')
    lines.extend(['', '表内为行策略对列策略的单局胜场，每对共 4 局。', '',
                  '| 策略 | ' + ' | '.join(ordered) + ' |', '| --- | ' + ' | '.join(['---:'] * len(ordered)) + ' |'])
    for player in ordered:
        cells = ['—' if other == player else str(head_to_head[player, other]) for other in ordered]
        lines.append('| ' + ' | '.join([player, *cells]) + ' |')
    lines.extend(['', '原有 24 局与新增 60 局使用相同地图、晶核种子和构建。'
                  '[合流三版逐座位比分](results/handdrawn/README.md) · '
                  '[custom01 新增 30 局](results/handdrawn/custom01-peers.jsonl) · '
                  '[custom02 新增 30 局](results/handdrawn/custom02-peers.jsonl)', ''])
    return lines


def top_six_league():
    path = RESULTS / 'top-six' / 'league.jsonl'
    if not path.exists() and not path.with_suffix('.jsonl.seeds.json').exists():
        return []
    seeds, manifest = read_frozen_seeds(path, 40)
    players = sorted(Build(name, digest) for name, digest in TOP_SIX_BUILDS.items())
    frozen = set(combinations(players, 2))
    series, _ = read_series(path, seeds, frozen=frozen)
    map_count = len(seeds)
    games_per_pair = 2 * map_count
    six_per_pair, extra_maps = divmod(map_count, 3)
    opponents = len(players) - 1
    games_per_player = games_per_pair * opponents
    maps_per_player = map_count * opponents
    six_per_player = six_per_pair * opponents
    lines = [
        f'## 六个发布版 · {map_count} 图循环榜', '',
        f'六个固定构建在同一批 {map_count} 张地图上两两交手，每对换位打 {games_per_pair} 局，'
        f'共 {games_per_pair * len(frozen):,} 局。'
        f'每对按种子升序每三张图组成一场六局制，共 {six_per_pair} 场，余下 {extra_maps} 张图计入地图和单局成绩。'
        f'每个版本的分母分别为 {games_per_player} 单局、{maps_per_player} 场换位地图对决和 {six_per_player} 场六局制。'
        f' [冻结种子清单]({manifest.relative_to(ROOT).as_posix()})',
        '',
    ]
    if path.is_file():
        lines += [f'[逐局记录]({path.relative_to(ROOT).as_posix()})', '']
    if len(series) != len(frozen):
        return lines + [f'已完成 {len(series)}/{len(frozen)} 对。全部对阵打满后生成正式名次和胜场矩阵。', '']

    match_results = {}
    singles, maps, six = Counter(), Counter(), Counter()
    margin = Counter()
    for group in series:
        for player, opponent in (group.sides, group.sides[::-1]):
            single_record, map_record, six_record = group.totals(player)
            match_results[player, opponent] = single_record
            singles[player] += single_record['win']
            maps[player] += map_record['win']
            six[player] += six_record['win']
            own, other = group.scores(player)
            margin[player] += own - other

    def ladder_key(player):
        return six[player], maps[player], singles[player], margin[player]

    lines += [
        '### 循环名次', '',
        '依次按六局制胜场、换位地图胜场、单局胜场和正常局净分排序。全部指标相同则并列。', '',
        '| 名次 | 策略构建 | 六局制胜场 | 换位地图胜场 | 单局胜场 | 正常局净分 |',
        '| ---: | --- | ---: | ---: | ---: | ---: |',
    ]
    last_key = None
    for position, player in enumerate(sorted(players, key=ladder_key, reverse=True), 1):
        key = ladder_key(player)
        if key != last_key:
            rank, last_key = position, key
        lines.append(f'| {rank} | {player.label} | {six[player]}/{six_per_player}'
                     f' | {maps[player]}/{maps_per_player} | {singles[player]}/{games_per_player}'
                     f' | {margin[player]:+,} |')

    lines += [
        '', '### 单局胜率名次', '',
        '按胜局数占全部单局的比例排序，胜率相同则并列。无胜方的单局计入分母。', '',
        '| 名次 | 策略构建 | 单局胜场 | 单局胜率 |',
        '| ---: | --- | ---: | ---: |',
    ]
    single_order = sorted(players, key=singles.__getitem__, reverse=True)
    previous_wins = None
    for position, player in enumerate(single_order, 1):
        wins = singles[player]
        if wins != previous_wins:
            rank, previous_wins = position, wins
        lines.append(f'| {rank} | {player.label} | {wins}/{games_per_player} | {wins / games_per_player:.1%} |')

    lines += [
        '', '### 逐对单局胜场', '',
        f'每格为行策略对列策略的单局胜场，占该对阵 {games_per_pair} 局。', '',
        '| 行策略 | ' + ' | '.join(player.name for player in single_order) + ' |',
        '| --- | ' + ' | '.join('---:' for _ in single_order) + ' |',
    ]
    for player in single_order:
        cells = ['—' if player == opponent else record(match_results[player, opponent])
                 for opponent in single_order]
        lines.append('| ' + ' | '.join([player.name, *cells]) + ' |')
    return lines + ['']


def render():
    ladder_anchors, ladder_anchors_pending = collect([('championship/ladder-anchors.jsonl', CHAMPIONSHIP_LADDER_SEEDS)])
    ladder_challengers, ladder_challengers_pending = collect([
        ('championship/ladder-challenger.jsonl', CHAMPIONSHIP_LADDER_SEEDS),
    ])
    championship, championship_pending = collect([('championship/validation.jsonl', CHAMPIONSHIP_VALIDATION_SEEDS)])
    ladder_second, ladder_second_pending = collect([
        ('championship/ladder-challenger-2.jsonl', CHAMPIONSHIP_LADDER_SEEDS),
    ])
    second, second_pending = collect([('championship/validation-2.jsonl', SECOND_VALIDATION_SEEDS)])
    comet = Build('comet', COMET_BUILD)
    meridian = Build('meridian', MERIDIAN_BUILD)
    comet_series, comet_manifest = extended_results(comet, 200)
    meridian_series, meridian_manifest = extended_results(meridian, 50)
    equinox = Build('equinox', '34e3e08c8ad115bc')
    equinox_series, equinox_manifest = extended_results(equinox, 50)
    early = [
        ('migration.jsonl', range(401, 404)), ('league.jsonl', range(401, 404)),
        ('tuning.jsonl', range(510, 513)), ('refinement.jsonl', range(620, 623)),
    ]
    development, dev_pending = collect(early + [
        ('search-budget/screen.jsonl', BUDGET_SEEDS[:6]),
        ('search-budget/refine.jsonl', BUDGET_SEEDS[:6]),
        *((path.relative_to(RESULTS).as_posix(), METHOD_SEEDS[:6])
          for path in sorted((RESULTS / 'finals-methods').glob('*-dev.jsonl'))),
    ])
    acceptance, acceptance_pending = collect([('acceptance.jsonl', (730, 731, 732, 803, 804, 805))])
    budget, budget_pending = collect([
        ('search-budget/validation.jsonl', BUDGET_SEEDS[6:]),
        ('search-budget/low_budget.jsonl', BUDGET_SEEDS[6:]),
    ])
    methods, methods_pending = collect([('finals-methods/validation.jsonl', METHOD_SEEDS[6:])])
    friendly, friendly_pending = collect([('head-to-head/20261212.jsonl', (18122026, 18122027, 18122028))])
    recheck, recheck_pending = collect([('finals-methods/release-recheck.jsonl', METHOD_SEEDS[6:])])
    controls, controls_pending = collect([
        ('finals-methods/anneal-ablation.jsonl', METHOD_SEEDS[6:]),
        *((path.relative_to(RESULTS).as_posix(), METHOD_SEEDS[6:])
          for path in sorted((RESULTS / 'finals-methods').glob('*-validation.jsonl'))),
    ])
    confirmed = methods + controls
    new_players = {side.name for group in confirmed for side in group.sides} - set(METHOD_ANCHORS)
    screened = [group for group in development if group.path.parent.name == 'finals-methods']
    dev_opponents = ('adaptive_exposure', 'c12')
    dev_players = {side.name for group in screened for side in group.sides} - set(dev_opponents)
    lines = [
        '# 决赛策略排名',
        '',
        '本页由 `python -B tools/rankings.py` 从仓库的决赛裁判记录生成。'
        '推送新的决赛记录时，GitHub Actions 会复算排名、生成运行摘要，并在分支仍对应同一提交时更新本页。',
        '',
        '每个构建保留结果中的摘要，显示前八位。v1.0.0 的 `submission` 在已知构建'
        ' `ec188d5cae6244d9` 上指向 `adaptive`，其他摘要独立统计。',
        '',
        '每张地图使用相同地图与晶核种子，双方换位打两局。每个对阵按种子升序每三张图组成一场六局制对决。'
        '两局和六局均先比较胜局数，打平后比较正常局的总分、总领先回合数、总响应时间。'
        '全为双败时记双败，其余裁判应裁定但本地无胜方的场次保留为未定。',
        '',
        '历史共同对手排名按最弱对阵的地图胜数、总地图胜数、'
        '总单局胜数依次排序。相同排名键并列。历史共同对手表的顺序为单局 · 两局换位 · 六局，数据为胜场／总场。'
        '同一地图对多个对手重复使用，合计胜率的分母不能视为独立地图数。'
        '不同批次和对阵强度不能合成全局名次。',
        '',
        *top_six_league(),
        *confluence_results(),
        *handdrawn_league(),
        *marker_league(),
        '## relay 持核防守试验', '',
        '两张手绘图上两种晶核序列的换位复测，以及对合流三版的 40 图配对结果。'
        '[胜场、被持核者截断次数与样本口径](results/core-defense/README.md)', '',
        '## 四强同图循环榜',
        '',
        *championship_ladder(ladder_anchors, ladder_challengers,
                             ladder_anchors_pending + ladder_challengers_pending, '第一轮'),
        '',
        *championship_ladder(ladder_anchors, ladder_second, ladder_anchors_pending + ladder_second_pending, '第二轮'),
        '',
        *meridian_50_ladder(meridian_series, meridian_manifest),
        '',
        '## 三对手 80% 门槛验收',
        '',
        *championship_validation(championship, championship_pending, '第一轮 · 51 张预留图'),
        '',
        *championship_validation(second, second_pending, '第二轮 · 另一批 51 张预留图'),
        '',
        *extended_validation(comet, 200, comet_series, comet_manifest),
        '',
        *extended_validation(meridian, 50, meridian_series, meridian_manifest),
        '',
        *extended_validation(equinox, 50, equinox_series, equinox_manifest),
        '',
        '## 新策略独立验收',
        '',
        '预留 51 图，每个候选须完成对 v1.1.0 `adaptive_exposure`、决赛 `c12` 和 `b2` 的整套换位。'
        '榜单仅纳入完成全部三组且共享对手构建的候选。',
        *comparison(confirmed, new_players, METHOD_ANCHORS),
        '', '### 同图升级对照', '',
        '两位验收候选与 v1.1.0 在同一批图上对阵 c12、b2。每张图和对手单独统计，名次仅在表内比较。',
        *comparison(confirmed, new_players | {'adaptive_exposure'}, ('c12', 'b2')),
        '', '### 开发筛选', '',
        '每对手 6 图。构建摘要包含共享头文件，即使只增加其他候选的代码也会改变摘要。开发记录按实际对手构建分别展示。',
        *comparison(screened, dev_players, dev_opponents),
        '',
        '## v1.1.0 搜索预算独立验收',
        '',
        '预留 51 图。两个预算版本在三个相同的决赛对手上比较，并保留直接交手记录。',
        *comparison(budget, {'adaptive_exposure', 'adaptive_exposure_fast'}, ('adaptive', 'c12', 'b2')),
    ]
    for heading, series, pending in [
        ('三策略直接交手（3 图友谊赛）', friendly, friendly_pending),
        ('独立验收对阵明细', methods + controls + budget + acceptance,
         methods_pending + controls_pending + budget_pending + acceptance_pending),
        ('发布源码复测（同图，单列）', recheck, recheck_pending),
        ('开发对阵明细', development, dev_pending),
    ]:
        lines += ['', f'## {heading}', '']
        if pending:
            lines += [f'另有 {pending} 组对阵尚未完成预定地图的双向换位，待完整后呈列。', '']
        if series:
            lines += ['| 统计一方 | 对手 | 单局胜场 | 换位胜场 | 六局胜场 | 记录 |',
                      '| --- | --- | ---: | ---: | ---: | --- |', *raw_rows(series)]
        else:
            lines.append('尚无完整对阵。')
    lines += [
        '', '开发阶段各组地图较少，用于筛选和调参。部分初赛策略作为陪练运行在决赛裁判中，'
        '仍显示原始名称。v1.0.0 并行复测和原版热身记录保留在 [结果说明](results/README.md)。',
        '', '## 策略索引', '',
        '| 策略 | 版本说明 | 首次四文件标签 |', '| --- | --- | --- |',
    ]
    present = {path.parent.name for path in (ROOT / 'variants').glob('*/README.md')}
    for name in sorted(set(PUBLISHED) | present):
        tag = (f'[strategy-{name}](https://github.com/linxiaohil/team097_final/tree/strategy-{name})'
               if name in PUBLISHED else '—')
        link = f'[README](variants/{name}/README.md)' if name in present else '—'
        lines.append(f'| `{name}` | {link} | {tag} |')
    return '\n'.join(lines) + '\n'


def collect(sources):
    series = []
    pending = 0
    for filename, seeds in sources:
        complete, skipped = read_series(RESULTS / filename, set(seeds))
        series.extend(complete)
        pending += skipped
    return series, pending


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Fail when the checked-in ranking differs')
    args = parser.parse_args()
    generated = render()
    if args.check:
        if not RANKINGS.is_file() or RANKINGS.read_text(encoding='utf-8') != generated:
            parser.error('RANKINGS.md is stale. Run python -B tools/rankings.py and commit the result.')
        return
    with RANKINGS.open('w', encoding='utf-8', newline='\n') as output:
        output.write(generated)


if __name__ == '__main__':
    main()
