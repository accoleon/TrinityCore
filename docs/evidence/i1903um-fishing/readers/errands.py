"""errands.py ARCHIVE: the salmon pools' refused clicks, the errands cancelled for a member that is beset, and every death with the errand it had in the 40 s before."""
from common import *
for k, (label, run, inst, start, end) in sorted(KEYS.items(), key=lambda x: x[1][0]):
    ref = [(round(sec(k, t)), SPEC.get(MEMBERS[g][2]), p["spawn"] % 1000, p.get("reason")) for t, g, p in rows(k, "gate", "use") if p.get("result") in ("refused", "gave_up")]
    dead = []
    for t, g, p in rows(k, "death", "died"):
        e = [(round(sec(k, u)), q.get("spawn", 0) % 1000) for u, _, q in rows(k, "gate", "errand", t - 40000, t, g)]
        dead.append(f"{sec(k, t):.0f} s {SPEC.get(MEMBERS[g][2])} by {p.get('killer_name')} errands before {e or 'none'}")
    boss = boss_at(k)
    print(label, ROUTE[k], f"boss {sec(k, boss):.0f}" if boss else "boss -", "refused", ref, "| deaths", dead)
