"""Which creatures live when the references pull Sentinel of Winter and Nanea, and when they die.

usage: uv run --no-project --with 'click>=8.5,<9' python3 boss_pull.py RUN_ID...

0 s: the first damage between the party and the boss. A creature: its first and last damage, the share of the damage it takes in all that it still has to take
at 0 s (its health there), its nearest distance is not logged. Creatures first hit up to 60 s before and 20 s after the pull; summons left out."""
import collections, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../i1903fl'))
import after_clock as A
NAME = {241869: 'Avatar of Determination', 241872: 'Frigid Mauler', 241874: 'Frostfang', 241876: 'Glacial Revenant', 241911: 'Terra Rumbler', 250478: 'The Winter Squall', 245139: 'e245139', 245143: 'e245143',
        245145: 'e245145', 245146: 'Grizzled Warbringer', 245148: 'e245148', 245190: 'e245190'}
m = A.mpc()
for rid in sys.argv[1:]:
    label, hits = A.ref(rid, m)
    for boss, name in ((A.SENT, 'Sentinel of Winter'), (A.NANEA, 'Nanea')):
        t0 = min(t for t, e, _, a in hits if e == boss and a); end = max(t for t, e, _, a in hits if e == boss)
        u = collections.defaultdict(list)
        for t, e, k, a in hits:
            if e not in A.SUMMONS and e != boss: u[(e, k)].append((t, a))
        rows = []; dead = []
        for (e, k), v in u.items():
            tot = sum(a for _, a in v); f = v[0][0] - t0; l = max(t for t, _ in v) - t0
            if tot < 5e6: continue
            if -60 <= l < 0: dead.append((l, e))
            if l >= 0 and f <= 20: rows.append((f, e, 100 * sum(a for t, a in v if t >= t0) / tot, l, tot / 1e6))
        last = max(dead, default=None)
        print(f"{label} {name}: pulled at {t0:.0f} s, fought {end - t0:.0f} s; last creature dead before the pull {last[0]:.0f} s" if last else f"{label} {name}: pulled at {t0:.0f} s, fought {end - t0:.0f} s; none dead in the 60 s before")
        for f, e, h, l, tot in sorted(rows): print(f"    {NAME.get(e, e)} {e} ({tot:.0f}M): first hit {f:+.0f} s, health at the pull {h:.0f}%, last hit {l:+.0f} s")
