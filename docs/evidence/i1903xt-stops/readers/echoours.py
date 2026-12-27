"""echoours.py ARCHIVE [LETTERS] [full]: every Primal Echo 1246957 of a Grizzled Warbringer 245146 in the plays, as echologs.py reads the stored logs: members struck, the first blow as a share of maximum health, yards to the caster,
the lowest health and the health removed in the 6 s after, and the presses of each member in the 6 s before and after."""
from common import *
import collections
let = next((a for a in sys.argv[2:] if a != 'full'), None); FULL = 'full' in sys.argv
q = lambda v, p: sorted(v)[min(len(v) - 1, int(len(v) * p))]
n = dead = 0; present, struck = collections.Counter(), collections.Counter(); hit, low, tot, yards = (collections.defaultdict(list) for _ in range(4)); casts = {w: collections.defaultdict(collections.Counter) for w in ('before', 'after')}
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    if let and l[0] not in let: continue
    gs = guids(k); G = ','.join(map(str, gs))
    dt = c.execute(f"select d.t,d.guid,d.spell,d.health_removed,d.absorbed,d.max_hp,d.hp,u.entry from damage_taken d left join unit u on u.id=d.source where d.run_id=? and d.t between ? and ? and d.guid in ({G})", (run, s, e)).fetchall()
    ev = [(t, ty, g, json.loads(p)) for t, ty, g, p in c.execute(f"select t,type,guid,payload from event_row where run_id=? and t between ? and ? and type in ('enemy_cast','cast_verified','defensive_order','external_cast','last_answer','full_heal','immunity_first','died','cast_unverified') order by t,id", (run, s, e))]
    died = [t for t, ty, g, p in ev if ty == 'died' and g in gs]
    for t, ty, _, p in ev:
        if ty != 'enemy_cast' or p.get('spell') != 1246957 or p.get('instance_id') != inst: continue
        n += 1; dead += sum(1 for d in died if t <= d <= t + 6000); line = []
        for g in gs:
            r = MEMBERS[g][3]; present[r] += 1; b = [x for x in dt if x[1] == g and -200 <= x[0] - t <= 6000]; f = [x for x in b if x[2] == 1246957 and x[0] - t < 500]
            if f: struck[r] += 1; hit[r].append(((f[0][3] or 0) + (f[0][4] or 0)) / max(1, f[0][5] or 1e9))
            if b: low[r].append(min((x[6] or 0) / max(1, x[5] or 1e9) for x in b)); tot[r].append(sum(x[3] or 0 for x in b) / max(1, b[0][5] or 1e9))
            press = [(x, y['spell']) for x, a, h, y in ev if h == g and abs(x - t) <= 6000 and (a in ('cast_verified', 'defensive_order', 'external_cast', 'cast_unverified') or (a in ('full_heal', 'immunity_first', 'last_answer') and y.get('what') == 'cast')) and y.get('spell')]
            for x, sp in press: casts['before' if x < t else 'after'][r, who(g)][sp] += 1
            line.append(f"{who(g)} hit {hit[r][-1] if f else 0:.2f} low {low[r][-1] if b else 1:.2f}: " + ', '.join(f"{(x - t) / 1000:+.1f} {spell(sp)}" for x, sp in press))
        if FULL: print(l, f"{sec(k, t):.1f}\n   " + '\n   '.join(line))
print('Primal Echoes', n, 'deaths within 6 s', dead)
for r in present: print(r, 'present', present[r], 'struck', struck[r], 'hit of max health median/p90 %.2f %.2f' % (q(hit[r], .5), q(hit[r], .9)) if hit[r] else '', 'lowest health p10/median %.2f %.2f' % (q(low[r], .1), q(low[r], .5)), 'health removed in 6 s median/p90 %.2f %.2f' % (q(tot[r], .5), q(tot[r], .9)))
for w in casts:
    for key in sorted(casts[w]): print(w, *key, ', '.join(f"{spell(a)} {b}" for a, b in casts[w][key].most_common(16)))
