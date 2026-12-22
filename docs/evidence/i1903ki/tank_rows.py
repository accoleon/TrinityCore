"""The Brewmaster of each party from its first hit taken to The Hoardmonger's: seconds in combat, casts, sphere heals, damage, deaths.
usage: tank_rows.py STORE:RUN:LETTER ..."""
import sqlite3, json, sys, statistics as st, collections as C
N = {121253: 'Keg Smash', 205523: 'Blackout Kick', 107270: 'Spinning Crane Kick', 100780: 'Tiger Palm', 115181: 'Breath of Fire', 148135: 'Chi Burst', 322101: 'Expel Harm'}
for a in sys.argv[1:]:
    f, run, w = a.rsplit(':', 2); db = sqlite3.connect('file:%s?mode=ro' % f, uri=True); rows = []
    boss = {}
    for g, n in db.execute("select guid, name from bot where name like ?", ('Viadok%s_' % w,)):
        ev = [(t, fe, ty, json.loads(p)) for t, fe, ty, p in db.execute("select t, feature, type, payload from event where run_id=? and guid=? and subsystem='Combat' and ((feature='damage' and type in ('done','taken','stagger_cleared')) or (feature='heal' and type='done')) order by t", (int(run), g))]
        end = next((t for t, fe, ty, p in ev if ty == 'taken' and p.get('source_entry') == 241812), None); ev = [e for e in ev if end is None or e[0] < end]
        if not ev: continue
        sec = {t // 1000 for t, fe, ty, p in ev if ty in ('taken', 'done') and fe == 'damage'}; m = len(sec) / 60
        cast = C.defaultdict(set); heal = C.Counter(); hn = C.Counter(); dmg = clr = lost = 0
        for t, fe, ty, p in ev:
            s = p.get('spell')
            if fe == 'damage' and ty == 'done': dmg += p['amount']; cast[s].add(t // 250)
            elif fe == 'heal': heal[s] += p['effective']; hn[s] += 1
            elif ty == 'stagger_cleared': clr += p['amount']
            elif ty == 'taken': lost += p.get('health_removed', 0)
        eh = hn[322101]
        dead = db.execute("select count(*) from event where run_id=? and guid=? and type in ('death','died') and t<?", (int(run), g, end or 9e15)).fetchone()[0]
        rows.append({'boss': bool(end), 'combat min': round(m, 1), 'Expel Harm': eh, 'sphere heals': hn[124507], 'run out': hn[178173], 'sphere healing /s': round((heal[124507] + heal[178173]) / (m * 60)), 'Expel Harm healing /s': round(heal[322101] / (m * 60)), 'health lost /s': round(lost / (m * 60)), 'Stagger cleared /s': round(clr / (m * 60)), 'damage /s': round(dmg / (m * 60)), 'deaths': dead, **{N[s] + ' /min': round(len(cast[s]) / m, 1) for s in N if s != 322101}})
    print('##', a.split('/')[-1], len(rows), 'parties')
    for k in rows[0]: v = [r[k] for r in rows]; print('  %-24s %s  median %s' % (k, v, round(st.median(map(float, v)), 1)))
