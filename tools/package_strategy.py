"""Export one finals bot from a Git revision as a four-file submission."""
import argparse
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
FILES = ("strategy.hpp", "bot.json", "CMakeLists.txt", "README.md")
PLANNER_INCLUDE = '#include "../../src/planner.hpp"'


def git_output(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args])


def standalone_header(entry_data, commit):
    header = entry_data.decode("utf-8")
    entry = header.splitlines()
    if PLANNER_INCLUDE in entry:
        planner = git_output("show", f"{commit}:src/planner.hpp").decode("utf-8").splitlines()
        if entry.count(PLANNER_INCLUDE) != 1 or planner[:1] != ["#pragma once"]:
            raise ValueError("The strategy or planner include layout changed")
        index = entry.index(PLANNER_INCLUDE)
        entry[index:index + 1] = planner[1:]
        header = "\n".join(entry) + "\n"
    includes = re.findall(r'^\s*#\s*include\s*"([^"]+)"', header, re.MULTILINE)
    if set(includes) != {"bot_sdk.hpp"}:
        raise ValueError(f"Unexpected local header dependencies: {includes}")
    return header.encode("utf-8")


def export(profile, revision, output):
    if not re.fullmatch(r"[A-Za-z0-9_-]+", profile):
        raise ValueError("Expected a strategy directory name from variants/")
    commit = git_output("rev-parse", "--verify", "--end-of-options", revision + "^{commit}").decode().strip()
    prefix = f"{commit}:variants/{profile}/"
    manifest = git_output("show", prefix + "bot.json")
    language = json.loads(manifest)["language"]
    if language == "python":
        names = ("strategy.py", "requirements.txt", "README.md")
    elif language == "cpp":
        names = ("strategy.hpp", "CMakeLists.txt", "README.md")
    else:
        raise ValueError(f"Unsupported submission language: {language}")
    files = {"bot.json": manifest, **{name: git_output("show", prefix + name) for name in names}}
    if language == "cpp":
        files["strategy.hpp"] = standalone_header(files["strategy.hpp"], commit)

    output.mkdir(parents=True, exist_ok=False)
    for name, data in files.items():
        (output / name).write_bytes(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", help="Strategy directory name under variants/")
    parser.add_argument("output", type=Path, help="New directory for the four submission files")
    parser.add_argument("--ref", default="HEAD", help="Source commit or development branch")
    args = parser.parse_args()
    export(args.profile, args.ref, args.output)


if __name__ == "__main__":
    main()
