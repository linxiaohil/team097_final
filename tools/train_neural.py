"""Train the finals opponent next-command model from replay snapshots."""
from argparse import ArgumentParser
from copy import deepcopy
from hashlib import sha256
from math import exp, log
from pathlib import Path
from random import Random
import json

DIRS = "UDLR"
DELTAS = ((0, -1), (0, 1), (-1, 0), (1, 0))
SPLITS = {"train": [730, 731, 732, 803], "tune": [804], "validation": [805]}


def examples(replay):
    board = replay["map"]
    size = board["size"]
    terrain = "".join(board["terrain"])
    boost = {y * size + x for z in board["boost_zones"] for x, y in z["cells"]}
    previous = replay["init"]
    owners, trail = list(previous["owner"]), list(previous["contour"])
    counts = [trail.count(str(i)) for i in range(2)]

    def tile(x, y):
        if 0 <= x < size and 0 <= y < size and terrain[y * size + x] != "#":
            return y * size + x
        return -1

    for frame in replay["frames"]:
        holder = previous["finals"]["core"]["holder"]
        for event in frame["finals"]["events"]:
            if event["t"] == "core_spawn":
                for seat, beam in enumerate(previous["beams"]):
                    if beam["alive"] and [beam["x"], beam["y"]] == event["pos"]:
                        holder = seat
        for seat, beam in enumerate(previous["beams"]):
            rival = previous["beams"][1 - seat]
            command = frame["cmds"][seat]
            if not beam["alive"] or not rival["alive"] or not command:
                continue
            heading = DIRS.index(beam["dir"])
            chosen = DIRS.index(command)
            if chosen == (heading ^ 1):
                chosen = heading
            x, y = beam["x"], beam["y"]
            rx, ry = rival["x"], rival["y"]
            steps = 1 + (holder == seat or y * size + x in boost)
            own, enemy = str(seat), str(1 - seat)
            candidates = {}
            for d, (dx, dy) in enumerate(DELTAS):
                if d == (heading ^ 1):
                    continue
                a = tile(x + dx, y + dy)
                ex, ey = x + steps * dx, y + steps * dy
                b = tile(ex, ey)
                if a < 0 or b < 0 or trail[a] == own or (owners[a] != own and trail[b] == own):
                    continue
                closed = counts[seat] > 0 and (owners[a] == own or owners[b] == own)
                runway = 0
                for step in range(1, 7):
                    ahead = tile(ex + step * dx, ey + step * dy)
                    if ahead < 0 or (not closed and trail[ahead] == own):
                        break
                    runway += 1
                distance = abs(ex - rx) + abs(ey - ry)
                candidates[d] = (
                    d == heading, owners[a] == own, owners[b] == own, closed,
                    trail[a] == enemy or trail[b] == enemy,
                    min(counts[seat], 24) / 24, min(counts[1 - seat], 24) / 24,
                    min(24, distance) / 24, (abs(x - rx) + abs(y - ry) - distance) / 2,
                    terrain[b] == "*", b in boost, runway / 6,
                )
            if chosen in candidates and len(candidates) > 1:
                yield tuple(candidates.values()), tuple(candidates).index(chosen)
        for i, owner, contour in frame["d"]:
            if trail[i] != ".":
                counts[int(trail[i])] -= 1
            if contour != ".":
                counts[int(contour)] += 1
            owners[i], trail[i] = owner, contour
        previous = frame


def forward(weights, output, candidates):
    hidden = [[max(0.0, row[0] + sum(w * f for w, f in zip(row[1:], x)))
               for row in weights] for x in candidates]
    scores = [sum(w * h for w, h in zip(output, row)) for row in hidden]
    maximum = max(scores)
    p = [exp(v - maximum) for v in scores]
    total = sum(p)
    return hidden, [v / total for v in p]


def scores(weights, output, data):
    nll = baseline_nll = correct = baseline_correct = 0
    for candidates, label in data:
        _, p = forward(weights, output, candidates)
        base = [6 if x[0] else 1 for x in candidates]
        nll -= log(p[label])
        baseline_nll -= log(base[label] / sum(base))
        correct += p[label] == max(p)
        baseline_correct += max(range(len(base)), key=base.__getitem__) == label
    n = len(data)
    return dict(samples=n, accuracy=correct / n, log_loss=nll / n,
                baseline_accuracy=baseline_correct / n, baseline_log_loss=baseline_nll / n)


def train(data, tune, epochs):
    rng = Random(43097)
    weights = [[rng.uniform(-.35, .35) for _ in range(13)] for _ in range(8)]
    output = [rng.uniform(-.25, .25) for _ in weights]
    order = list(range(len(data)))
    best = None
    for epoch in range(1, epochs + 1):
        rng.shuffle(order)
        rate = .025 / (1 + .22 * (epoch - 1))
        for index in order:
            candidates, label = data[index]
            hidden, p = forward(weights, output, candidates)
            p[label] -= 1.0
            for i, row in enumerate(weights):
                w = output[i]
                for x, h, residual in zip(candidates, hidden, p):
                    if h[i] > 0:
                        factor = rate * residual * w
                        row[0] -= factor
                        for j, value in enumerate(x, 1):
                            row[j] -= factor * value
                        output[i] -= rate * residual * h[i]
        nll = scores(weights, output, tune)["log_loss"]
        print(epoch, nll, flush=True)
        if best is None or nll < best[0]:
            best = nll, deepcopy(weights), list(output), epoch
    return best[1:]


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("replays", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("evidence", type=Path)
    parser.add_argument("--epochs", type=int, default=5)
    args = parser.parse_args()
    if args.epochs < 1:
        parser.error("epochs must be positive")
    sources, data = {}, {}
    for split, seeds in SPLITS.items():
        sources[split], data[split] = [], []
        for seed in seeds:
            paths = sorted(args.replays.glob(f"{seed}-*.json"))
            if not paths:
                parser.error(f"No replays for seed {seed}")
            for path in paths:
                raw = path.read_bytes()
                replay = json.loads(raw)
                if replay["stage"] != "finals" or replay.get("core_seed") != seed:
                    parser.error(f"Wrong replay rules or seed in {path}")
                sources[split].append(dict(file=path.name, sha256=sha256(raw).hexdigest()))
                data[split].extend(examples(replay))
        print(split, len(sources[split]), len(data[split]), flush=True)
    weights, output, epoch = train(data["train"], data["tune"], args.epochs)

    def row(values):
        return "{" + ", ".join(f"{v:.9g}" for v in values) + "}"

    fragment = "    static constexpr double weights[8][13] = {\n" + "".join(
        "        " + row(values) + ",\n" for values in weights)
    fragment += "    };\n    static constexpr double output[8] = " + row(output) + ";\n"
    args.output.write_bytes(fragment.encode())
    report = dict(splits=SPLITS, sources=sources, best_epoch=epoch, epochs=args.epochs,
                  weights_sha256=sha256(fragment.encode()).hexdigest(),
                  metrics={split: scores(weights, output, subset) for split, subset in data.items()})
    args.evidence.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
