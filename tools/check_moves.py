"""Check the actual compiled bot on short positions with one safe next command."""
import sys

from matches import build, bot_dir
from engine.game import Game
from engine.protocol import init_message, turn_message
from sdk.cpp.cpp_gateway import NativeStrategy


def position(me, other, *, walls=(), boost=False, holder=-1, restarts=False, targets=()):
    rows = [list('.' * 41) for _ in range(41)]
    for x, y in walls:
        rows[y][x] = '#'
    zones = [{'marker': p, 'cells': [p]} for p in ([20, 20], [15, 25], [25, 15])]
    if boost:
        zones[0]['cells'].append(list(me[:2]))
    game = Game(dict(stage='finals', id='decision-test', size=41, calib=[[5, 5], [35, 35]],
                     boost_zones=zones, terrain=[''.join(row) for row in rows]))
    for beam, value in zip(game.beams, (me, other)):
        beam.x, beam.y, beam.dir = value
    for x, y in targets:
        game.owner[game.idx(x, y)] = 0
    if holder >= 0:
        game.core_state, game.core_holder, game.core_hold_left = 'held', holder, 7
    if restarts:
        game.beams[1].alive, game.beams[1].respawn = False, 1
    for side, beam in enumerate(game.beams):
        cell = game.idx(beam.x, beam.y)
        if beam.alive and game.owner[cell] != side:
            game.trail[cell] = side
    return game


def verify(binary, directory, label, game, expected, opponent):
    game.prepare_turn()
    bot = NativeStrategy(binary, directory)
    try:
        bot.handle(init_message(game, 0))
        cmd = bot.handle(turn_message(game))['cmd']
    finally:
        bot.close()
    if cmd != expected:
        raise AssertionError(f'{label}: expected {expected}, received {cmd}')
    game.step([cmd, opponent])
    if not game.beams[0].alive:
        raise AssertionError(f'{label}: referee eliminated the bot')
    print(label, cmd)


def main():
    name = sys.argv[1] if len(sys.argv) > 1 else 'submission'
    binary, _ = build(name)
    tests = [
        ('core: second step hits defect', position((10, 10, 'R'), (30, 30, 'L'),
           holder=0, walls=[(12, 10), (10, 9)]), 'D', 'L'),
        ('boost: stationary opponent on ordinary friendly land', position((20, 20, 'R'), (23, 20, 'L'),
           boost=True, walls=[(20, 19)], targets=[(20, 20), (21, 20), (22, 20), (20, 21), (20, 22)]), 'D', 'L'),
        ('enemy core: second step reaches stationary bot', position((20, 18, 'D'), (22, 19, 'L'),
           holder=1, walls=[(19, 18)], targets=[(20, 18), (20, 19), (21, 18)]), 'R', 'L'),
        ('restart: avoid finishing on enemy spawn', position((34, 35, 'R'), (35, 35, 'D'),
           restarts=True, walls=[(34, 34)]), 'D', 'D'),
        ('calibration: protected landing in head collision', position((4, 5, 'R'), (6, 5, 'L'),
           walls=[(4, 4), (4, 6)]), 'R', 'L'),
    ]
    for label, game, cmd, opponent in tests:
        verify(binary, bot_dir(name), label, game, cmd, opponent)


if __name__ == '__main__':
    main()
