"""make_stage.py ROOT GATHER.stage ARCHIVE.sqlite OUT: the parties of GATHER.stage, each standing as the keys of ARCHIVE stood when the last creature of the
route's pulls 1 to 9 (the first gather) had died: those pulls dead, and each spell of 40 s and more with the median of the seconds it had left."""
import collections, importlib.machinery, importlib.util, json, re, statistics, subprocess, sys
from pathlib import Path
root, party, archive, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
PULLS, ROUTE = 9, "log-22980036"
sys.path[:0] = [str(root / "tools/mplus-run"), str(root / "tools/mplus-compare")]
def load(name, path):
    loader = importlib.machinery.SourceFileLoader(name, str(path))
    mod = importlib.util.module_from_spec(importlib.util.spec_from_loader(name, loader)); sys.modules[name] = mod
    loader.exec_module(mod); return mod
run = load("mplus_run", root / "tools/mplus-run/mplus-run")
places, arc, mpc = run.places, run.arc, run.mpc
layout = places.Layout(root / "tools/mplus-run/dungeons/den-of-nalorakk.toml")
base = {}
def recovery(spell):
    if spell not in base:
        rows = json.loads(subprocess.run([str(root / "dev-tools/wowdb2/bin/wowdb2"), "--json", "find", "SpellCooldowns", "--where", f"SpellID={spell}"], capture_output=True, text=True).stdout or "[]")
        rows = rows if isinstance(rows, list) else rows.get("rows", rows.get("matches", []))
        rows = [r.get("fields", r) for r in rows if not r.get("fields", r).get("DifficultyID")]
        base[spell] = max([max(r["RecoveryTime"], r["CategoryRecoveryTime"]) for r in rows] or [0]) / 1000
    return base[spell]
db = arc.Archive(archive)
way = layout.route(ROUTE)
keys, gaps = [], collections.defaultdict(list)
for key in db.keys(mpc.SPEC_NAMES, layout.mode):
    rows = db.read(key, 2100)
    side = places.Side(layout, rows.damage, rows.taken, rows.end)
    spawn = {e.creature: e.spawn for e in rows.engaged}
    first = [t for g, t in side.killed.items() if way.get(spawn.get(g), 99) <= PULLS and t < 200]
    if len(first) < 15:
        print(key.label, "first gather", len(first), "dead, left out"); continue
    end = max(first)
    dead = {spawn[g] for g, t in side.killed.items() if t <= end and spawn.get(g)}
    casts = {(key.members[g]["spec"], sp): sorted(v) for (g, sp), v in rows.casts.items() if g in key.members}
    for k, v in casts.items():
        gaps[k] += [b - a for a, b in zip(v, v[1:]) if b - a > 3]
    keys.append((key.label, end, dead, casts, rows))
left = collections.defaultdict(list)
for label, end, dead, casts, rows in keys:
    print(f"{label}: the first gather is dead at {end:.1f}; dead spawns {len(dead)}, outside pulls 1-{PULLS}: {sorted(s for s in dead if way.get(s, 99) > PULLS)}")
    for k, v in casts.items():
        before = [t for t in v if t < end]
        if before and recovery(k[1]) >= 40:
            left[k].append(max(0.0, before[-1] + min(gaps[k] + [recovery(k[1])]) - end))
left = {k: round(statistics.median(v + [0] * (len(keys) - len(v)))) for k, v in left.items()}
left = {k: v for k, v in left.items() if v >= 3}
count = collections.Counter(s for _, _, dead, _, _ in keys for s in dead if way.get(s, 99) > PULLS)
extra = sorted(s for s, n in count.items() if n * 2 >= len(keys))
def norm(words): return "".join(sorted(re.sub(r"[^a-z ]", " ", words.lower()).split())).replace(" ", "")
text = party.read_text()
blocks = [b.rstrip() for b in re.split(r"(?m)^(?=(?:bot|party) )", text)[1:]]
out_blocks, who = ["# Sixteen parties at +21 on route log-22980036 before the second gather, pulls 1 to 9 dead (readers/make_stage.py)."], {}
for b in blocks:
    if b.startswith("bot "):
        name, cls, spec = re.match(r"bot (\S+) \S+(?: Elf)? \S+ (\w+) (\w+) 90", b).groups()
        who[norm(f"{spec} {cls}")] = name
    else:
        b = "\n".join([b, f"  pulls_done {PULLS}"] + [f"  cooldown {who[norm(s)]} {sp} {sec}" for (s, sp), sec in sorted(left.items())])
        who = {}
    out_blocks.append(b)
out.write_text("\n\n".join(out_blocks) + "\n")
print("other spawns dead in half the keys", extra); print(left)
