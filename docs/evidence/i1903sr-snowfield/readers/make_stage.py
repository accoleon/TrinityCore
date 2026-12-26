"""make_stage.py ROOT PARTY.stage ARCHIVE.sqlite OUT [COPIES]: COPIES parties of PARTY.stage that stand as the keys of ARCHIVE stood when The
Hoardmonger died: the boss cleared, the route's pulls up to PULLS dead, the other spawns dead in half the keys or more, and each spell of 40 s and more
with the median of the seconds it had left."""
import collections, importlib.machinery, importlib.util, json, re, statistics, subprocess, sys
from pathlib import Path
root, party, archive, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
COPIES, PULLS, BOSS = int(sys.argv[5]) if len(sys.argv) > 5 else 14, 8, 241812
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
keys, gaps = [], collections.defaultdict(list)
for key in db.keys(mpc.SPEC_NAMES, layout.mode):
    rows = db.read(key, 2100)
    side = places.Side(layout, rows.damage, rows.taken, rows.end)
    end = max(t for g, t in side.killed.items() if side.entry[g] == BOSS)
    spawn = {e.creature: e.spawn for e in rows.engaged}
    dead = {spawn[g] for g, t in side.killed.items() if t <= end and spawn.get(g)}
    casts = {(key.members[g]["spec"], sp): sorted(v) for (g, sp), v in rows.casts.items() if g in key.members}
    for k, v in casts.items():
        gaps[k] += [b - a for a, b in zip(v, v[1:]) if b - a > 3]
    keys.append((key.label, end, dead, casts, rows))
way = layout.route("blood")
left = collections.defaultdict(list)
for label, end, dead, casts, rows in keys:
    print(f"{label}: The Hoardmonger dies at {end:.1f}; dead spawns {len(dead)}, outside pulls 1-{PULLS}: {sorted(s for s in dead if way.get(s, 99) > PULLS)}")
    for k, v in casts.items():
        before = [t for t in v if t < end]
        if before and recovery(k[1]) >= 40:
            left[k].append(max(0.0, before[-1] + min(gaps[k] + [recovery(k[1])]) - end))
left = {k: round(statistics.median(v + [0] * (len(keys) - len(v)))) for k, v in left.items()}
left = {k: v for k, v in left.items() if v >= 3}
count = collections.Counter(s for _, _, dead, _, _ in keys for s in dead if way.get(s, 99) > PULLS)
extra = sorted(s for s, n in count.items() if n * 2 >= len(keys))
lines = party.read_text().split("\n")
at = next(i for i, l in enumerate(lines) if l.startswith("party "))
names = lines[at].split()[1].split(",")
block = "\n".join(l for l in lines if not l.startswith("#")).rstrip()
def norm(words): return "".join(sorted(re.sub(r"[^a-z ]", " ", words.lower()).split())).replace(" ", "")
who = {norm(f"{spec} {cls}"): name for name, cls, spec in re.findall(r"^bot (\S+) \S+ \S+ (\w+) (\w+) 90$", block, re.M)}
print("specs of the archive", sorted({s for s, _ in left}), "of the file", who)
cool = [f"  cooldown {who[norm(s)]} {sp} {sec}" for (s, sp), sec in sorted(left.items())]
add = ["  cleared 3207", f"  pulls_done {PULLS}"] + (["  dead " + " ".join(map(str, extra))] if extra else []) + cool
block += "\n" + "\n".join(add)
text = [f"# {COPIES} parties of the group of blood.stage, staged as the keys stood when The Hoardmonger died (readers/make_stage.py)."]
for n in range(COPIES):
    new = block
    for name in names:
        new = re.sub(r"\b%s\b" % name, name[:-2] + "sr" + "abcdefghijklmnop"[n], new)
    text += [new.replace("keystone 586 20", "keystone 586 21"), ""]
out.write_text("\n".join(text))
print("\n".join(add))
