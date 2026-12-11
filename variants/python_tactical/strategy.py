from collections import deque
from heapq import nlargest
from time import perf_counter


DIRECTIONS = 'UDLR'
NO_CELL = -1
INF = 1000


class Strategy:
    def __init__(self, init):
        self.side = init.seat
        self.max_turns = init.max_turns
        board = init.map
        self.size = size = board.size
        self.total = total = size * size
        self.x = [i % size for i in range(total)]
        self.y = [i // size for i in range(total)]
        self.bits = [1 << i for i in range(total)]
        self.full = (1 << total) - 1
        self.left = sum(self.bits[i] for i in range(0, total, size))
        self.right = self.left << (size - 1)
        row = (1 << size) - 1
        self.edge = row | (row << (total - size)) | self.left | self.right
        self.claimable = sum(self.bits[i] for i in range(total) if board.base[i] < 0 and board.tiles[i] != '#')
        self.key = sum(self.bits[i] for i in range(total) if board.tiles[i] == '*')
        self.boost = [board.move_steps(x, y) == 2 for x, y in zip(self.x, self.y)]
        self.neighbors = []
        for x, y in zip(self.x, self.y):
            self.neighbors.append(tuple(
                ny * size + nx if 0 <= nx < size and 0 <= ny < size and board.tiles[ny * size + nx] != '#' else NO_CELL
                for nx, ny in ((x, y - 1), (x, y + 1), (x - 1, y), (x + 1, y))))

    def distance(self, a, b):
        return abs(self.x[a] - self.x[b]) + abs(self.y[a] - self.y[b])

    def move(self, start, heading, boosted):
        first = self.neighbors[start][heading]
        if first == NO_CELL:
            return ()
        if not boosted:
            return (first,)
        last = self.neighbors[first][heading]
        return () if last == NO_CELL else (first, last)

    def home_distances(self, owned):
        dist = [INF] * self.total
        queue = deque()
        for i, side in enumerate(owned):
            if side == self.side:
                dist[i] = 0
                queue.append(i)
        while queue:
            cell = queue.popleft()
            for nxt in self.neighbors[cell]:
                if nxt != NO_CELL and dist[nxt] == INF:
                    dist[nxt] = dist[cell] + 1
                    queue.append(nxt)
        return dist

    def reachable_from_edge(self, blocked):
        free = self.full ^ blocked
        reached = self.edge & free
        while True:
            near = ((reached & ~self.right) << 1) | ((reached & ~self.left) >> 1)
            near |= (reached << self.size) | (reached >> self.size)
            new = reached | (near & free)
            if new == reached:
                return reached
            reached = new

    def closure_values(self, start, heading, owned, trail, hostile, home, enemy, core, hold, remaining, first_dirs, deadline):
        trace = [i for i, bit in enumerate(self.bits) if trail & bit]
        cells = trace + [start]
        bounds = (min(self.x[i] for i in cells), min(self.y[i] for i in cells),
                  max(self.x[i] for i in cells), max(self.y[i] for i in cells))
        threat = [self.distance(i, enemy) if enemy != NO_CELL else INF for i in range(self.total)]
        slack = min((threat[i] for i in trace), default=INF)
        # Each beam node carries the contour drawn on the simulated route.
        layer = [(0.0, start, heading, -1, trail, len(trace), bounds, slack, hold)]
        closures = {d: [] for d in first_dirs}
        seen_closed = set()
        for elapsed in range(min(24, remaining)):
            if not layer or perf_counter() >= deadline:
                break
            next_layer = {}
            for _, cell, facing, first, path, length, box, danger, hold_until in layer:
                dirs = first_dirs if first == -1 else range(4)
                for direction in dirs:
                    if direction == (facing ^ 1):
                        continue
                    positions = self.move(cell, direction, elapsed < hold_until or self.boost[cell])
                    if not positions:
                        continue
                    first_dir = direction if first == -1 else first
                    next_path, next_len, next_danger, next_hold = path, length, danger, hold_until
                    x0, y0, x1, y1 = box
                    for nxt in positions:
                        bit = self.bits[nxt]
                        if next_path & bit:
                            break
                        x, y = self.x[nxt], self.y[nxt]
                        x0, y0, x1, y1 = min(x0, x), min(y0, y), max(x1, x), max(y1, y)
                        if nxt == core and next_hold == 0:
                            next_hold = elapsed + 51
                        if owned & bit:
                            if next_len:
                                signature = first_dir, next_path
                                if signature not in seen_closed:
                                    seen_closed.add(signature)
                                    area = (x1 - x0 + 1) * (y1 - y0 + 1)
                                    risk = max(0.20, 1.0 - 0.09 * max(0, elapsed + 2 - next_danger))
                                    multiplier = 1.0 + 0.30 * (elapsed < next_hold)
                                    future = multiplier * risk / (9 + elapsed)
                                    closures[first_dir].append(((0.50 * area + next_len) * future, next_path, future, multiplier))
                                break
                        else:
                            next_path |= bit
                            next_len += 1
                            next_danger = min(next_danger, threat[nxt])
                    else:
                        end = positions[-1]
                        if next_len and home[end] > 2 * (remaining - elapsed - 1):
                            continue
                        next_box = x0, y0, x1, y1
                        area = (x1 - x0 + 1) * (y1 - y0 + 1)
                        penalty = 1.2 * max(0, elapsed + home[end] / 2 - next_danger)
                        priority = 0.29 * area + 0.72 * next_len - 0.42 * home[end] - penalty
                        if core != NO_CELL:
                            priority += 5 if next_hold else 0.65 * (self.distance(start, core) - self.distance(end, core))
                        key = end, direction, first_dir, next_box
                        node = (priority, end, direction, first_dir, next_path, next_len, next_box, next_danger, next_hold)
                        if key not in next_layer or priority > next_layer[key][0]:
                            next_layer[key] = node
            layer = nlargest(27, next_layer.values(), key=lambda node: node[0])
        values = {}
        already_enclosed = self.full ^ self.reachable_from_edge(owned)
        for direction, candidates in closures.items():
            for _, path, factor, multiplier in nlargest(5, candidates):
                enclosed = self.full ^ self.reachable_from_edge(owned | path)
                captured = self.claimable & (path | (enclosed & ~already_enclosed))
                gain = captured.bit_count() + 2 * (captured & self.key).bit_count()
                stolen = captured & hostile
                swing = stolen.bit_count() + 2 * (stolen & self.key).bit_count()
                values[direction] = max(values.get(direction, 0.0), (gain + swing / multiplier) * factor)
        return values

    def tactical_values(self, game, state, directions, enemy_dirs, own_length, enemy_length, remaining):
        side, other = self.side, 1 - self.side
        start_diff = state.score[side] - state.score[other]
        values = {}
        for direction in directions:
            outcomes = []
            for reply in enemy_dirs:
                commands = [DIRECTIONS[reply], DIRECTIONS[reply]]
                commands[side] = DIRECTIONS[direction]
                result = game.copy()
                result.step(commands)
                short = (result.score(side) - result.score(other) - start_diff) * 0.42
                if not result.beams[side].alive:
                    short -= 100 + 1.5 * own_length
                if state.enemy.alive and not result.beams[other].alive:
                    short += 8 + 0.32 * enemy_length
                if remaining > 4 and result.core_state == 'held':
                    previous = game.core_holder if game.core_state == 'held' else -1
                    if result.core_holder != previous:
                        short += min(20, result.core_hold_left * 0.40) * (1 if result.core_holder == side else -1)
                if remaining == 1:
                    short += 1000 if result.winner == side else (-1000 if result.winner == other else 0)
                outcomes.append(short)
            values[direction] = 0.8 * min(outcomes) + 0.2 * (sum(outcomes) / len(outcomes))
        return values

    def act(self, state):
        started = perf_counter()
        me, other = state.me, state.enemy
        if not me.alive:
            return me.dir
        game = state.game
        here, there = game.idx(me.x, me.y), game.idx(other.x, other.y)
        direction, enemy_direction = DIRECTIONS.index(me.dir), DIRECTIONS.index(other.dir)
        core_holder = game.core_holder if game.core_state == 'held' else -1
        boosted = self.boost[here] or core_holder == self.side
        moves = {d: self.move(here, d, boosted) for d in range(4) if d != (direction ^ 1)}
        first_dirs = [d for d, path in moves.items() if path and game.trail[path[0]] != self.side
                      and (game.owner[path[0]] == self.side or game.trail[path[-1]] != self.side)]
        remaining = self.max_turns - state.turn + 1
        owned = hostile = trail = enemy_trail = 0
        for i, (owner, contour) in enumerate(zip(game.owner, game.trail)):
            bit = self.bits[i]
            if owner == self.side:
                owned |= bit
            elif owner != -1:
                hostile |= bit
            if contour == self.side:
                trail |= bit
            elif contour != -1:
                enemy_trail |= bit

        core = NO_CELL
        hold = 0
        if game.core_state == 'on_ground' and game.core_pos is not None:
            core = game.idx(*game.core_pos)
        elif game.core_state == 'held' and game.core_holder == self.side:
            hold = game.core_hold_left
        enemy_dirs = [d for d in range(4) if d != (enemy_direction ^ 1)] if other.alive else [enemy_direction]
        enemy_boost = self.boost[there] or core_holder == 1 - self.side
        enemy_touch = other.alive and any(
            trail & self.bits[i] for d in enemy_dirs
            for i in (self.move(there, d, enemy_boost) or (self.neighbors[there][d],)) if i != NO_CELL)
        touch = any((enemy_trail & self.bits[i]) or (trail and owned & self.bits[i]) or core == i
                    for path in moves.values() for i in path)
        tactical = {}
        if not first_dirs or enemy_touch or touch or remaining == 1 or (other.alive and self.distance(here, there) <= 5) or other.restart_in == 1:
            tactical = self.tactical_values(game, state, moves, enemy_dirs, trail.bit_count(), enemy_trail.bit_count(), remaining)
        if not first_dirs or remaining == 1:
            return DIRECTIONS[max(moves, key=lambda d: tactical[d])]

        home = self.home_distances(game.owner)
        capture = self.closure_values(here, direction, owned, trail, hostile, home, there if other.alive else NO_CELL,
                                      core, hold, remaining, first_dirs, started + 0.036)
        result = {}
        for d in first_dirs:
            end = moves[d][-1]
            fallback = -0.65 * home[end] if trail else -0.10 * home[end]
            if core != NO_CELL and remaining > 6:
                fallback += 0.32 * (self.distance(here, core) - self.distance(end, core))
            result[d] = max(fallback, capture.get(d, -INF)) + tactical.get(d, 0.0)
        return DIRECTIONS[max(result, key=result.get)]
