"""The wowmidnight checkout the contrib/bots generators read.

REPO is the root repository that holds tools/observe/observe and dev-tools/wowdb2, resolved in order:
WOWMIDNIGHT_ROOT; a parent directory of this file; the parent of the TrinityCore clone's common git directory
(<root>/trinitycore/.git, which a linked worktree of the clone also reports); ~/wowmidnight.
"""
import os
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent


def _is_root(p):
    return (p / "tools/observe/observe").is_file() and (p / "dev-tools/wowdb2").is_dir()


def _candidates():
    env = os.environ.get("WOWMIDNIGHT_ROOT")
    if env:
        yield Path(env).expanduser()
        return
    yield from HERE.parents
    out = subprocess.run(["git", "-C", str(HERE), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                         capture_output=True, text=True)
    if out.returncode == 0 and out.stdout.strip():
        yield Path(out.stdout.strip()).parent.parent
    yield Path.home() / "wowmidnight"


def repo_root():
    cands = list(_candidates())
    for p in cands:
        if _is_root(p):
            return p
    return cands[0] if os.environ.get("WOWMIDNIGHT_ROOT") else Path.home() / "wowmidnight"


REPO = repo_root()
