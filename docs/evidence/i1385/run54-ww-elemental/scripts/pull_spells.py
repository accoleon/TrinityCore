"""Every spell hit of named bots (their summons included) inside one encounter of a bots-events.sqlite (read-only): damage share
by spell. usage: python3 -I pull_spells.py <bots-events.sqlite> <encounter id> <bot name> [<bot name> ...]"""
import collections, json, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
t0, t1 = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (int(sys.argv[2]),)).fetchone()
for name in sys.argv[3:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    by = collections.Counter(); n = collections.Counter()
    for (p,) in db.execute("SELECT payload FROM event WHERE guid=? AND t>=? AND t<? AND feature='metrics' AND type='spellhit'", (g, t0, t1)):
        p = json.loads(p)
        if p.get('kind') == 'heal' or p.get('victim') == name or (p.get('caster') == p.get('victim')): continue
        if p.get('caster_entry') == 0 and p.get('caster') != name: continue
        key = str(p['spell']) if not p.get('caster_entry') else f"pet {p['caster_entry']} {p['spell']}"
        by[key] += p['amount']; n[key] += 1
    total = sum(by.values())
    print(f'{name}: {total} spell damage in encounter {sys.argv[2]} ({(t1 - t0) / 1000:.1f} s), melee swings not included')
    for k, a in by.most_common():
        print(f'  {k:>18} {a:>11} {100 * a / total:6.1f} {n[k]:>5}')
    print()
