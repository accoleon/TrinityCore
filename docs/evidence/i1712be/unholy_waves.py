"""Unholy Death Knight damage per ability (owner and summons) per pull: k/s, hits, crit %, per hit.
usage: python3 unholy_waves.py TAG=DB:E1,E2,E3 [TAG=DB:...]"""
import sqlite3, collections, sys
G = {}
tags = []
for arg in sys.argv[1:]:
    tag, rest = arg.split('=', 1)
    db, encs = rest.rsplit(':', 1)
    tags.append(tag)
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    for e in map(int, encs.split(',')):
        d = c.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
        rows = c.execute("select s.source_entry,s.spell,s.amount,s.hits,s.crits from encounter_spell s join encounter_player p "
                         "on p.encounter=s.encounter and p.guid=s.guid where s.encounter=? and p.spec=252 and s.kind='damage'", (e,)).fetchall()
        G[(tag, e)] = (d, rows)
for (tag, e), (d, rows) in G.items():
    print(f"{tag} enc {e}: {d:.1f}s {sum(r[2] for r in rows)/d/1000:.1f} k/s")
agg = {t: collections.defaultdict(lambda: [0.0, 0, 0, 0]) for t in tags}
for (tag, e), (d, rows) in G.items():
    n = sum(1 for k in G if k[0] == tag)
    for se, sp, am, hi, cr in rows:
        a = agg[tag][(se, sp)]
        a[0] += am / d / 1000 / n; a[1] += hi / n; a[2] += cr / n; a[3] += am / n
keys = sorted(set().union(*[set(v) for v in agg.values()]), key=lambda k: -max(agg[t][k][0] for t in tags))
print(f"{'entry:spell':<18}" + ''.join(f"{t + ' k/s hits crit% per':>32}" for t in tags))
for k in keys[:45]:
    row = ''
    for t in tags:
        ks, hi, cr, am = agg[t][k]
        row += f"{ks:8.1f} {hi:6.0f} {100*cr/hi if hi else 0:5.0f}% {am/hi if hi else 0:8.0f}  "
    print(f"{k[0]:>8}:{k[1]:<9}" + row)
