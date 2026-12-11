"""Melee active % per spec (mean over the bots of the spec, per pull) for pulls of two event files. args: before.sqlite ids after.sqlite ids"""
import sqlite3, sys
SPEC = {70: 'Retribution', 71: 'Arms', 72: 'Fury', 73: 'Protection', 104: 'Guardian', 251: 'Frost DK'}
def per_pull(path, ids):
    db = sqlite3.connect(path); out = {}
    for e in ids:
        for sp, a, p in db.execute("select spec, active_ms, present_ms from encounter_player where encounter=?", (e,)):
            if sp in SPEC and p:
                out.setdefault(sp, {}).setdefault(e, []).append(100.0 * a / p)
    return {sp: {e: sum(v) / len(v) for e, v in d.items()} for sp, d in out.items()}
b = per_pull(sys.argv[1], list(map(int, sys.argv[2].split(','))))
a = per_pull(sys.argv[3], list(map(int, sys.argv[4].split(','))))
print(f"{'spec':12s} {'before per pull':28s} {'mean':>6s} | {'after per pull':22s} {'mean':>6s}")
for sp, name in SPEC.items():
    bv, av = b.get(sp, {}), a.get(sp, {})
    bm = sum(bv.values()) / len(bv); am = sum(av.values()) / len(av)
    print(f"{name:12s} {' '.join(f'{v:5.1f}' for v in bv.values()):28s} {bm:6.1f} | {' '.join(f'{v:5.1f}' for v in av.values()):22s} {am:6.1f}")
allb = [v for d in b.values() for v in d.values()]; alla = [v for d in a.values() for v in d.values()]
