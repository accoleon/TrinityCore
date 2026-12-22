"""group_deadly.py ALL.pkl DBDIR: every raid cooldown a group_deadly order spent at The Hoardmonger (first pulls and later ones; DBDIR holds the archives by short name): when after a bellow, each member's health when the order was
issued and when it was cast, whether the plan held that cooldown for a later bellow, how the health went from the order to the cast, who died within 6 s; and what met the next bellow."""
import sqlite3, json, pickle, sys
DB = {'run4': ('hm', 3), 'run5': ('hw', 2), 'hp1': ('hp', 4), 'hp2': ('hp', 5), 'hv': ('hv', 5), 'hy1': ('hy', 3), 'hy2': ('hy', 4), 'ic': ('ic', 3), 'ig': ('ig', 5), 'id': ('id', 4), 'ilnew': ('il', 4), 'ilbase': ('il', 5), 'base': ('iqboth', 3), 'new': ('iqboth', 4)}
P = pickle.load(open(sys.argv[1], 'rb')); N = 0; K = []
for lab, (f, run) in DB.items():
    c = sqlite3.connect(f'file:{sys.argv[2]}/{f}.sqlite?mode=ro', uri=True)
    for enc, o, z, inst in c.execute('select id,opened_ms,ended_ms,instance_id from encounter where run_id=? and encounter_id=3207', (run,)).fetchall():
        who = [n for n, in c.execute('select name from encounter_player where encounter=?', (enc,))]; p = next((p for p in P if p['lab'] == lab and who and who[0][-3:] == p['party'] and z and abs((z - o) / 1000 - p['dur']) < .01), None)
        if not p: continue
        iss = {}; held = []
        for t, y, pl in c.execute("select t,type,payload from event where run_id=? and t between ? and ? and (type='cooldown_plan' or (type='order' and payload like '%\"group_deadly\"%')) order by t", (run, o, z)).fetchall():
            d = json.loads(pl); x = (t - o) / 1000
            if y == 'cooldown_plan':
                if d.get('instance') == inst and d.get('status') == 'planned': held.append((x, d['spell'], x + d['eta_ms'] / 1000))
                continue
            if d.get('bot') not in who: continue
            if d['state'] == 'issued': iss[d['order_id']] = x
            if d['state'] != 'fired' or d['order_id'] not in iss: continue
            N += 1; a = iss[d['order_id']]; b = max((v for v in p['bel'] if v <= x), default=0); nb = next((v for v in p['bel'] if v > x), None)
            at = lambda s, w: next((h for q, h in reversed(p['hp'][s]) if q <= w), 1.0); alive = [s for s in p['M'] if not any(m == s and q < a for q, m in p['died'])]
            low = {s: min([h for q, h in p['hp'][s] if a - .25 <= q <= a + .05] + [at(s, a)]) for s in alive}; plan = [h for h in held if h[1] == d['spell'] and h[0] <= a and h[2] > x + 5]
            dead = [(s, round(q - x, 1)) for q, s in p['died'] if x < q < x + 6]; nx = [r for q, s, r in p['raid'] if nb and nb - 9 <= q <= nb + 1.5]
            K.append((bool(plan), min(low.values()), min(at(s, x) for s in alive), bool(dead)))
            print(f"{lab:6s} {p['party']} bellow {round((b - 9) / 40.1) + 1 if b else 0} +{x - b:4.1f} s {d['spell_name'][:20]:20s} {'HELD for +%.0f s' % (plan[-1][2] - x) if plan else 'free':16s} | when issued " + ' '.join(f'{s[:3]} {low[s]:.2f}' for s in alive) + f" | cast {x - a:.1f} s later " + ' '.join(f'{s[:3]} {at(s, x):.2f}' for s in alive) + f" | dead within 6 s {dead or '-'} | next bellow under {nx or 'nothing' if nb else '(none)'}")
h = [k for k in K if k[0]]; print(f"\n{N} casts by group_deadly, {len(h)} of a cooldown the plan held; of those the lowest member had more than 25 percent again when it was cast in {sum(k[2] > .25 for k in h)}, more than 40 in {sum(k[2] > .4 for k in h)}; somebody died within 6 s in {sum(k[3] for k in h)}")
