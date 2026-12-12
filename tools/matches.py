"""Play paired 600-turn finals games through the kit's timed HTTP referee."""
import argparse
import json
from collections import Counter
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
from contextlib import ExitStack
from hashlib import sha256
import os
from pathlib import Path
import re
import secrets
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT.parents[1]
sys.path.insert(0, str(KIT))

from engine.maps import generate, load_map
from engine.match import Match, ProcessBot
from engine.protocol import dumps
from engine.replay import verify_replay
from sdk.cpp.build import build_bot
from sdk.submission import submission_language


def bot_dir(name):
    if name == 'submission':
        return ROOT
    for directory in (ROOT / 'variants' / name, KIT / 'bots' / name, ROOT / '.bench' / 'candidates' / name):
        if (directory / 'bot.json').is_file():
            return directory
    raise ValueError(f'Unknown bot {name}')


def build(name):
    source = bot_dir(name)
    language = submission_language(source)
    if language == 'python':
        digest = sha256()
        for path in [source / 'bot.json', source / 'requirements.txt', *sorted(source.rglob('*.py'))]:
            digest.update(path.relative_to(source).as_posix().encode() + b'\0' + path.read_bytes())
        return None, digest.hexdigest()[:16]
    if language != 'cpp':
        raise ValueError(f'Batch build supports Python and C++ submissions, got {language}')
    sdk = KIT / 'sdk' / 'cpp'
    files = [source / 'strategy.hpp', source / 'CMakeLists.txt', source / 'bot.json',
             sdk / 'main.cpp', sdk / 'bot_sdk.hpp', sdk / 'CMakeLists.txt']
    digest = sha256()
    seen = set()
    while files:
        path = files.pop().resolve()
        if path in seen:
            continue
        seen.add(path)
        data = path.read_bytes()
        digest.update(path.name.encode() + b'\0' + data)
        for inc in re.findall(rb'^\s*#include\s+"([^"]+)"', data, re.M):
            header = path.parent / inc.decode()
            if header.is_file():
                files.append(header)
    rev = digest.hexdigest()[:16]
    work = ROOT / '.bench' / (name + '-' + rev)
    binary = work / 'bin' / ('bot.exe' if os.name == 'nt' else 'bot')
    if not binary.is_file():
        work.mkdir(parents=True, exist_ok=True)
        build_bot(source, work)
    return binary, rev


class BuiltBot(ProcessBot):
    """Only reuse the CMake output; the SDK gateway and all referee limits still run."""
    def __init__(self, name, binary):
        super().__init__(bot_dir(name))
        self.binary = binary

    def _command(self):
        return ([sys.executable, '-E', '-B', '-u', '-m', 'sdk.cpp.cpp_gateway',
                 str(self.binary), '--cwd', str(self.directory)], KIT)


def read_manual_map(path):
    data = path.read_bytes()
    digest = sha256(data).hexdigest()
    board, _ = load_map({'file': data.decode('utf-8'), 'sha256': digest}, stage='finals')
    return board.to_payload(), digest


def play(job):
    names, seed, builds, replay_dir, *manual = job
    board = manual[0][0] if manual else generate(seed, 'finals')
    with ExitStack() as resources:
        bots = [BuiltBot(name, builds[name][0]) if builds[name][0] else ProcessBot(bot_dir(name)) for name in names]
        for bot in bots:
            resources.callback(bot.close)
        game, errors, replay = Match(board, bots, names=names, run_id=f'run-{secrets.randbits(64)}.1',
                                     stage='finals', core_seed=seed).play()
    stats = [Counter(), Counter()]
    for frame in replay['frames']:
        for event in frame['events']:
            if 's' in event:
                stats[event['s']][event['t']] += 1
                if event['t'] == 'bounty':
                    stats[event['s']]['bounty_score'] += event['total']
                if event['t'] == 'core_bonus':
                    stats[event['s']]['closure_bonus'] += event['bonus']
    times = [obs['us'] for obs in replay['observations'] if 'us' in obs]
    samples = [sorted(pair[s] for pair in times) for s in (0, 1)]
    row = dict(seed=seed, core_seed=seed, players=names, builds=[builds[n][1] for n in names],
               **replay['result'], errors=errors, bonus=game.bonus_score, events=stats,
               max_ms=[us[-1] / 1000 if us else 0 for us in samples],
               p99_ms=[us[(99 * len(us) - 1) // 100] / 1000 if us else 0 for us in samples],
               over_100ms=[sum(t >= 100_000 for t in us) for us in samples],
               requests=len(times))
    prefix = ''
    if manual:
        digest = manual[0][1]
        row.update(map_id=board['id'], map_sha256=digest)
        prefix = digest[:16] + '-'
    if replay_dir:
        verify_replay(replay, board=board)
        path = replay_dir / f'{prefix}{seed}-{names[0]}-{names[1]}.json'
        path.write_text(dumps(replay), encoding='utf-8')
    return row


def pending_jobs(path, jobs, builds, map_sha256=None):
    """Validate prior rows before resuming the identical schedule."""
    planned = {(tuple(job[0]), job[1]) for job in jobs}
    done = set()
    if path.exists():
        with path.open(encoding='utf-8') as source:
            for number, line in enumerate(source, 1):
                row = json.loads(line)
                names = tuple(row['players'])
                key = names, row['seed']
                if (key in done or key not in planned or row['core_seed'] != row['seed']
                        or row.get('map_sha256') != map_sha256
                        or row['builds'] != [builds[n][1] for n in names]
                        or not all(k in row for k in ('reason', 'winner', 'turns', 'score', 'errors'))):
                    raise ValueError(f'{path}:{number}: result differs from the requested run')
                done.add(key)
    return [job for job in jobs if (tuple(job[0]), job[1]) not in done]


DEFAULT_MAP_COUNT = 50
MAX_JOBS = 3


def random_map_seeds(output, resume):
    manifest = output.with_suffix(output.suffix + '.seeds.json')
    if resume and manifest.exists():
        seeds = json.loads(manifest.read_text(encoding='utf-8'))
        if (not isinstance(seeds, list) or not seeds
                or not all(type(seed) is int and 0 <= seed < 2**31 for seed in seeds)
                or len(set(seeds)) != len(seeds)):
            raise ValueError(f'Invalid seed schedule in {manifest}')
        return seeds
    if output.exists():
        raise ValueError(f'Existing results at {output}; use their original seed schedule to resume')
    seeds = secrets.SystemRandom().sample(range(2**31), DEFAULT_MAP_COUNT)
    manifest.parent.mkdir(parents=True, exist_ok=True)
    with manifest.open('x', encoding='utf-8') as stream:
        json.dump(seeds, stream)
        stream.write('\n')
    return seeds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pair', nargs=2, action='append', required=True, metavar=('A', 'B'))
    parser.add_argument('--seeds', nargs='+', type=int, help=f'Explicit seeds for replaying a schedule; default: {DEFAULT_MAP_COUNT} distinct random maps')
    parser.add_argument('--map-file', type=Path, help='Use one official finals JSON map for all games and both seats')
    parser.add_argument('--jobs', type=int, choices=range(1, MAX_JOBS + 1), default=1,
                        help='Concurrent matches, one by default and at most three')
    parser.add_argument('--build-jobs', type=int, choices=range(1, MAX_JOBS + 1), default=1,
                        help='Precompile bots sequentially by default; up to three single-job builds')
    parser.add_argument('--out', type=Path, required=True, help='New JSON Lines file')
    parser.add_argument('--resume', action='store_true', help='Keep completed seats for the same builds and schedule')
    parser.add_argument('--replays', type=Path, help='Also save and independently verify each replay')
    args = parser.parse_args()
    try:
        manual = read_manual_map(args.map_file) if args.map_file is not None else None
        if args.seeds is None:
            args.seeds = [1] if manual else random_map_seeds(args.out, args.resume)
    except (OSError, ValueError) as exc:
        parser.error(f'{args.map_file}: {exc}')
    if len(set(args.seeds)) != len(args.seeds):
        parser.error('Use distinct map seeds')
    if any(a == b for a, b in args.pair) or len({frozenset(pair) for pair in args.pair}) != len(args.pair):
        parser.error('Use distinct opponents and list each pair once')
    tmp = ROOT / '.bench' / 'tmp'
    tmp.mkdir(parents=True, exist_ok=True)
    for key in ('TEMP', 'TMP', 'TMPDIR'):
        os.environ[key] = str(tmp)
    tempfile.tempdir = str(tmp)
    names = sorted({n for pair in args.pair for n in pair})
    os.environ['CMAKE_BUILD_PARALLEL_LEVEL'] = '1'
    print(f'Preparing {len(names)} bots (up to {args.build_jobs} simultaneous builds)...', flush=True)
    with ThreadPoolExecutor(args.build_jobs) as builders:
        builds = dict(zip(names, builders.map(build, names)))
    print(f'All bots ready; match concurrency: {args.jobs}.', flush=True)
    if args.replays:
        args.replays.mkdir(parents=True, exist_ok=True)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    jobs = [(names, seed, builds, args.replays) for seed in args.seeds
            for pair in args.pair for names in (pair, pair[::-1])]
    if manual:
        jobs = [(*job, manual) for job in jobs]
    if args.resume:
        jobs = pending_jobs(args.out, jobs, builds, manual[1] if manual else None)
    with args.out.open('a' if args.resume else 'x', encoding='utf-8') as out, ExitStack() as resources:
        if args.jobs == 1:
            results = map(play, jobs)
        else:
            # Each referee has its own Python interpreter and timing threads.
            pool = resources.enter_context(ProcessPoolExecutor(args.jobs))
            futures = [pool.submit(play, job) for job in jobs]
            results = (future.result() for future in as_completed(futures))
        for row in results:
            print(dumps(row), file=out, flush=True)
            print(row['seed'], *row['players'], row['score'], 'errors', row['errors'], flush=True)


if __name__ == '__main__':
    main()
