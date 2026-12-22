"""pack_window.py EVENTS.sqlite START_MS END_MS LETTERS OUT.pkl : the damage and casts of the named parties' bots in the layout
hits_by_targets.py reads, so a dummy window of this slice compares with the reference the same way a party run does."""
import json, pickle, sqlite3, statistics as st, sys
db, a, b, letters, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5]
SPEC = {'Viadok': 'Monk-Brewmaster', 'Kukokarn': 'Shaman-Restoration', 'Tuflashor': 'Druid-Feral', 'Tretrarreis': 'Warrior-Arms', 'Saedragliax': 'Rogue-Outlaw'}
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
B = {g: dict(spec=SPEC[n[:-1]], label=n, guid=g, dmg=[], casts=[], aps=[]) for g, n in c.execute('select guid,name from bot') if n[:-1] in SPEC and n[-1] in letters}
for t, g, k, p in c.execute("select t,guid,subsystem||'.'||feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat' and feature in ('damage','rotation') order by t", (a, b)):
    if g not in B: continue
    d = json.loads(p); s = (t - a) / 1000
    if k == 'Combat.damage.done' and not d.get('source_entry'): B[g]['dmg'].append((s, d['spell'], d['amount'], d['target_guid'], bool(d.get('crit'))))
    elif k == 'Combat.damage.white' and d['hand'] == 'main': B[g]['aps'].append(d['ap'])
    elif k in ('Combat.rotation.cast_verified', 'Combat.rotation.cast_unverified'): B[g]['casts'].append((s, d['spell']))
for x in B.values(): x['ap'] = st.median(x.pop('aps') or [0])
pickle.dump({'bots': B}, open(out, 'wb')); print({x['label']: (len(x['dmg']), len(x['casts']), round(x['ap'])) for x in B.values()})
