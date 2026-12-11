"""Summarize paired finals games from matches.py from one player's perspective."""
import argparse
from collections import defaultdict
import json
from pathlib import Path

NORMAL = {'limit', 'lead_turns', 'time', 'tie'}


def outcome(games, player):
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
        return 'double_loss'
    for value in (net_wins, score, lead, time):
        if value:
            return 'win' if value > 0 else 'loss'
    return 'undecided'


def summarize(rows, player):
    by_opponent = defaultdict(lambda: defaultdict(list))
    for game in rows:
        if player in game['players']:
            side = game['players'].index(player)
            by_opponent[game['players'][1 - side]][game['seed']].append(game)
    for opponent, by_seed in sorted(by_opponent.items()):
        games = []
        maps = []
        for seed, pair in sorted(by_seed.items()):
            if (len(pair) != 2 or pair[0]['players'] != pair[1]['players'][::-1]
                    or pair[0]['core_seed'] != pair[1]['core_seed']):
                raise ValueError(f'{player} / {opponent}, seed {seed}: incomplete or mismatched pair')
            games.extend(pair)
            maps.append(outcome(pair, player))
        six = [outcome(games[i:i + 6], player) for i in range(0, len(games) - 5, 6)]
        wins = errors = delta = bonus = 0
        for game in games:
            side = game['players'].index(player)
            wins += game['winner'] == side
            errors += game['errors'][side]
            delta += game['score'][side] - game['score'][1 - side]
            bonus += game['bonus'][side]
        yield dict(opponent=opponent, wins=wins, games=len(games), score_diff=delta, bonus=bonus,
                   errors=errors, map_wins=maps.count('win'), maps=len(maps),
                   six_wins=six.count('win'), six_total=len(six), six_outcomes=six)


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
