"""Summarize paired finals games from matches.py from one player's perspective."""
import argparse
from collections import Counter, defaultdict
import json
from math import sqrt
from pathlib import Path

NORMAL = {'limit', 'lead_turns', 'time', 'tie'}


def decision(games, player):
    net_wins = 0
    score = lead = time = 0
    for game in games:
        side = game['players'].index(player)
        other = 1 - side
        net_wins += int(game['winner'] == side) - int(game['winner'] == other)
        if game['reason'] in NORMAL:
            score += game['score'][side] - game['score'][other]
            lead += game['lead_turns'][side] - game['lead_turns'][other]
            time += game['time_us'][other] - game['time_us'][side]
    if all(game['reason'] == 'double_loss' for game in games):
        return 'double_loss', 'double_loss'
    for reason, value in zip(('wins', 'score', 'lead_turns', 'time_us'), (net_wins, score, lead, time)):
        if value:
            return ('win' if value > 0 else 'loss'), reason
    return 'undecided', 'undecided'


def outcome(games, player):
    return decision(games, player)[0]


def wilson95(wins, count):
    """Approximate 95% interval with one independent map as the sampling unit."""
    if not count:
        return None
    z = 1.95996398454
    rate = wins / count
    center = rate + z * z / (2 * count)
    radius = z * sqrt(rate * (1 - rate) / count + z * z / (4 * count * count))
    return [round(max(0, center - radius) / (1 + z * z / count), 4),
            round(min(1, (center + radius) / (1 + z * z / count)), 4)]


def summarize(rows, player):
    by_opponent = defaultdict(lambda: defaultdict(list))
    for game in rows:
        if player in game['players']:
            side = game['players'].index(player)
            by_opponent[game['players'][1 - side]][game['seed']].append(game)
    for opponent, by_seed in sorted(by_opponent.items()):
        games = []
        maps = []
        pair_reasons = Counter()
        split_pairs = 0
        for seed, pair in sorted(by_seed.items()):
            if (len(pair) != 2 or pair[0]['players'] != pair[1]['players'][::-1]
                    or pair[0]['core_seed'] != pair[1]['core_seed']):
                raise ValueError(f'{player} / {opponent}, seed {seed}: incomplete or mismatched pair')
            games.extend(pair)
            result, reason = decision(pair, player)
            maps.append(result)
            pair_reasons[reason] += 1
            winners = {g['players'][g['winner']] for g in pair if g['winner'] in (0, 1)}
            split_pairs += len(winners) == 2
        six_decisions = [decision(games[i:i + 6], player) for i in range(0, len(games) - 5, 6)]
        six = [result for result, _ in six_decisions]
        wins = errors = delta = bonus = 0
        time_us = requests = 0
        max_ms = 0.0
        for game in games:
            side = game['players'].index(player)
            wins += game['winner'] == side
            errors += game['errors'][side]
            delta += game['score'][side] - game['score'][1 - side]
            bonus += game['bonus'][side]
            time_us += game['time_us'][side]
            requests += game.get('requests', game['turns'])
            max_ms = max(max_ms, game['max_ms'][side])
        yield dict(opponent=opponent, wins=wins, games=len(games), score_diff=delta, bonus=bonus,
                   errors=errors, map_wins=maps.count('win'), maps=len(maps),
                   six_wins=six.count('win'), six_total=len(six), six_outcomes=six,
                   map_win_ci95=wilson95(maps.count('win'), len(maps)),
                   split_pairs=split_pairs, pair_decisions=dict(pair_reasons),
                   six_decisions=dict(Counter(why for _, why in six_decisions)),
                   mean_rtt_ms=round(time_us / (1000 * requests), 3) if requests else None,
                   max_rtt_ms=max_ms)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('results', type=Path)
    parser.add_argument('--player', default='submission')
    args = parser.parse_args()
    with args.results.open(encoding='utf-8') as stream:
        rows = [json.loads(line) for line in stream if line.strip()]
    summary = list(summarize(rows, args.player))
    if not summary:
        parser.error(f'No games for {args.player}')
    for entry in summary:
        print(json.dumps(entry, ensure_ascii=False))


if __name__ == '__main__':
    main()
