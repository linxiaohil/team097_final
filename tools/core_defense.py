"""Count decisions and deaths by pre-move crystal holder in verified finals replays."""
import argparse
from collections import Counter
import json
from pathlib import Path


def decision_holder(previous, events):
    # A crystal spawning under a living beam is picked up in preparation.
    # Movement pickups and steals affect subsequent decisions.
    holder = previous['finals']['core']['holder']
    for event in events:
        if event['t'] == 'core_spawn':
            for beam in previous['beams']:
                if beam['alive'] and [beam['x'], beam['y']] == event['pos']:
                    return beam['seat']
    return holder


def death_cause(events, seat):
    for i, event in enumerate(events):
        if event['t'] != 'down' or event['s'] != seat:
            continue
        # The restart collision is emitted immediately before down, respawn.
        if (i > 0 and events[i - 1]['t'] == 'collide' and i + 1 < len(events)
                and events[i + 1]['t'] == 'respawn' and events[i + 1]['s'] == 1 - seat):
            return 'restart_collision'
        for item in events:
            if item['t'] == 'cut' and item['s'] == 1 - seat:
                return 'cut'
            if item['t'] in ('selfcut', 'crash') and item['s'] == seat:
                return item['t']
        if any(item['t'] == 'collide' for item in events):
            return 'collision'
        raise ValueError(f'Missing death reason: {events}')
    return None


def analyze(replay, player, totals, examples):
    seat = replay['players'].index(player)
    previous = replay['init']
    contour = list(previous['contour'])
    cells = contour.count(str(seat))
    for frame in replay['frames']:
        events = frame['events']
        if previous['beams'][seat]['alive']:
            holder = decision_holder(previous, events)
            state = 'own' if holder == seat else 'opponent' if holder == 1 - seat else 'unheld'
            counts = totals[state]
            counts['alive_turns'] += 1
            counts['turns_with_trail'] += cells > 0
            cause = death_cause(events, seat)
            if cause:
                counts[cause] += 1
                if state == 'opponent':
                    examples.append(dict(map=replay['map']['id'], players=replay['players'],
                                         core_seed=replay.get('core_seed'), turn=frame['turn'],
                                         cause=cause, starting_trail=cells))
        for index, _, value in frame['d']:
            cells += int(value == str(seat)) - int(contour[index] == str(seat))
            contour[index] = value
        previous = frame


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--player', default='relay')
    args = parser.parse_args()
    totals = {state: Counter() for state in ('opponent', 'own', 'unheld')}
    examples = []
    games = 0
    for path in sorted(args.directory.rglob('*.json')):
        replay = json.loads(path.read_bytes())
        if not isinstance(replay, dict) or replay.get('stage') != 'finals' or args.player not in replay.get('players', []):
            continue
        analyze(replay, args.player, totals, examples)
        games += 1
    if not games:
        parser.error(f'No finals replays for {args.player}')
    print(json.dumps(dict(player=args.player, games=games, totals=totals, examples=examples),
                     ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
