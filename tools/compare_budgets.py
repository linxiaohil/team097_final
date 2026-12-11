"""Compare two frozen bots on identical maps against common opponents."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import random
from statistics import mean

from standings import decision


def paired_maps(path, player, opponents):
    groups = defaultdict(list)
    with path.open(encoding='utf-8') as stream:
        for line in stream:
            game = json.loads(line)
            if player not in game['players']:
                continue
            side = game['players'].index(player)
            other = game['players'][1 - side]
            if other in opponents:
                groups[(game['seed'], other)].append(game)
    wins = {}
    for key, pair in groups.items():
        if (len(pair) != 2 or pair[0]['players'] != pair[1]['players'][::-1]
                or any(game['core_seed'] != key[0] for game in pair)):
            raise ValueError(f'Incomplete or mismatched pair {key}')
        result, _ = decision(pair, player)
        if result not in ('win', 'loss'):
            raise ValueError(f'Map {key} has no single winner')
        wins[key] = int(result == 'win')
    return wins


def compare(high, low, opponents):
    seeds = sorted({seed for seed, _ in high})
    keys = {(seed, opponent) for seed in seeds for opponent in opponents}
    if not seeds or high.keys() != keys or low.keys() != keys:
        raise ValueError('The two result files must cover the same complete seed/opponent matrix')
    differences = [sum(high[seed, o] - low[seed, o] for o in opponents) for seed in seeds]
    # Resampling a map retains both seats and all opponents for both variants.
    rng = random.Random(971211)
    draws = sorted(sum(rng.choices(differences, k=len(seeds))) / len(keys) for _ in range(10000))
    return dict(maps=len(seeds), opponents=opponents, comparisons=len(keys),
                high_wins=sum(high.values()), low_wins=sum(low.values()),
                high_only=sum(high[k] > low[k] for k in keys), low_only=sum(high[k] < low[k] for k in keys),
                map_rate_difference=round(mean(differences) / len(opponents), 4),
                paired_bootstrap_ci95=[round(draws[249], 4), round(draws[9749], 4)])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('high_file', type=Path)
    parser.add_argument('low_file', type=Path)
    parser.add_argument('--high', required=True)
    parser.add_argument('--low', required=True)
    parser.add_argument('--opponents', nargs='+', required=True)
    args = parser.parse_args()
    if len(set(args.opponents)) != len(args.opponents):
        parser.error('List each common opponent once')
    high = paired_maps(args.high_file, args.high, args.opponents)
    low = paired_maps(args.low_file, args.low, args.opponents)
    print(json.dumps(compare(high, low, args.opponents)))


if __name__ == '__main__':
    main()
