"""A slice's bot side of wcl_hit_stat.py: each named bot's non-crit hits (mean, min, count) and crit rate of the named
spells from bots-events.sqlite spellhit rows (read-only), optionally only on one victim and after a time.
usage: python3 -I bot_hit_stat.py <bots-events.sqlite> <victim|-> <since epoch ms>[-<until epoch ms>] <bot>:<spell,...>[:<primary stat>] ..."""
import json, sqlite3, statistics as st, sys
path, victim = sys.argv[1], sys.argv[2]
since, _, until = sys.argv[3].partition('-')
since, until = int(since), int(until) if until else 1 << 62
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
for arg in sys.argv[4:]:
    parts = arg.split(':')
    name, spells = parts[0], [int(x) for x in parts[1].split(',')]
    prim = float(parts[2]) if len(parts) > 2 else None
    row = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    if not row: print(f'{name}: unknown'); continue
    g = row[0]
    hits = [json.loads(p) for (p,) in db.execute(
        "SELECT payload FROM event WHERE guid=? AND t>=? AND t<? AND feature='metrics' AND type='spellhit'", (g, since, until))]
    for s in spells:
        hs = [h for h in hits if h.get('spell') == s and h.get('kind') in ('dmg', 'periodic') and (victim == '-' or h.get('victim') == victim)]
        if not hs: print(f'{name} {s}: no hits'); continue
        nc = [h['amount'] + h.get('absorbed', 0) for h in hs if not h.get('crit')]
        crit = sum(1 for h in hs if h.get('crit')) / len(hs)
        if not nc: print(f'{name} {s}: {len(hs)} hits, all crits'); continue
        ratio = f' max {max(nc)} non-crit mean / primary {st.mean(nc) / prim:.2f}' if prim else ''
        print(f'{name} {s} (caster {hs[0].get("caster")}): non-crit mean {st.mean(nc):.0f} min {min(nc)} n {len(nc)} crit {100 * crit:.0f}% sp {hs[-1].get("sp")}{ratio}')
