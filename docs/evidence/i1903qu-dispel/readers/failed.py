#!/usr/bin/env python3
"""failed.py DB:RUN ... [-v] - every dispel order on an aura worth 40 % of its bearer's health or more that ended refused or expired or fired later than 1 s after it was accepted: what its bot cast and which gate
refused its spell between the acceptance and the end, whether bot and bearer stood on two sides of the cloud (1309964 ticks each second inside it)."""
import sys, json, sqlite3, collections
OFFGCD = {415091, 498, 31821, 31884, 19236, 47788, 586, 10060, 642, 6940, 121536}
NAME = {19750: 'Flash of Light', 82326: 'Holy Light', 85673: 'Word of Glory', 275773: 'Judgment', 1022: 'Blessing of Protection', 1044: 'Blessing of Freedom', 2061: 'Flash Heal', 1262763: 'Benediction', 2050: 'Holy Word: Serenity', 33076: 'Prayer of Mending', 64843: 'Divine Hymn', 1291894: 'Soulcoiler Ritual Vessel', 14914: 'Holy Fire', 585: 'Smite', 77472: 'Healing Wave', 1064: 'Chain Heal', 188443: 'Chain Lightning', 20473: 'Holy Shock', 432459: 'Holy Bulwark', 24275: 'Hammer of Wrath', 853: 'Hammer of Justice', 61295: 'Riptide', 470411: 'Flame Shock'}
tot = collections.Counter(); n_all = 0
for arg in [a for a in sys.argv[1:] if a != '-v']:
    p, run = arg.rsplit(':', 1); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    runs = {i: (s, rt) for i, s, rt in c.execute('select instance_id,started_ms,route from keystone_run where run_id=?', (run,))}
    O = collections.defaultdict(list)
    for i, t, g, pl in c.execute("select instance_id,t,guid,payload from event_row where run_id=? and subsystem='Group' and feature='controller' and type='order' and payload like '%\"kind\":\"dispel\"%' order by id", (run,)):
        d = json.loads(pl); O[i, d['order_id']].append((t, g, d))
    for (i, _), v in O.items():
        if i not in runs or v[0][2]['reason'] == 'own' or v[0][2]['loss_pct'] < 40: continue
        n_all += 1
        st = {d['state']: (t, d) for t, g, d in v}; g = v[0][1]; d0 = v[0][2]; tgt = d0['target_guid']
        end, dl = v[-1][0], v[-1][2]; acc = st.get('accepted', (None,))[0]
        late = acc and 'fired' in st and st['fired'][0]-acc > 1000
        if dl['state'] not in ('refused', 'expired') and not late: continue
        a = acc or v[0][0]; z = st['fired'][0] if late else end
        ins = lambda m: c.execute('select 1 from damage_taken where guid=? and spell=1309964 and t between ? and ? limit 1', (m, a-1000, z+1000)).fetchone() is not None
        two = g != tgt and ins(g) != ins(tgt)
        ev = []
        for t, f, ty, pl in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and feature in ('rotation','movement','hazard') order by id", (g, a-100, z)):
            d = json.loads(pl); ev.append((t-a, f, ty, d))
        gates = collections.Counter(d['gate'] for _, _, ty, d in ev if d.get('what') == 'not_cast' and str(d.get('spell', '')).split(' ')[0] in (str(d0['spell']), d0['spell_name']))
        blow = [(t/1000, d['spell'], 'blow') for t, _, ty, d in ev if ty == 'blow_heal' and d['what'] != 'drops_cast']
        row = [((t-a-d.get('read_ms', 0))/1000, d['spell'], 'row') for t, d in ((t, json.loads(pl)) for t, pl in c.execute("select t,payload from event_row where guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified') order by id", (g, a-100, z+4000)))]
        row = [r for r in row if -.05 <= r[0] <= (z-a)/1000 and r[1] != d0['spell'] and r[1] not in OFFGCD and not any(b[1] == r[1] and abs(b[0]-r[0]) < .4 for b in blow)]
        casts = sorted((round(t, 2), NAME.get(sp, sp), w) for t, sp, w in blow+row)
        chan = c.execute('select spell from member_sample where guid=? and t between ? and ? and spell not null and spell<>0 order by t limit 1', (g, a-300, a+500)).fetchone()
        cs = NAME.get(chan[0], chan[0]) if chan else None
        cause = 'interference' if gates.get('interference') or two else 'refused: '+dl['reason'] if dl['state'] == 'refused' and dl['reason'] != 'busy' else next(iter(gates), None) or (f"{casts[0][2]} {casts[0][1]}" if casts else f'casting {cs}' if cs else 'waits for the global cooldown' if late else 'nothing seen')
        tot[dl['state'] if not late else 'fired late', dl['reason'], cause] += 1
        if '-v' in sys.argv:
            s, rt = runs[i]
            print(f"{p.split('/')[-1][:2]} {rt[-8:]} i{i} {(a-s)/1000:.1f} s {d0['bot']}{'(self)' if g==tgt else ''} {d0['spell_name']} aura {d0['aura']} loss {d0['loss_pct']:.0f} -> {'fired late' if late else dl['state']} {dl['reason']} after {(z-a)/1000:.2f}; {cause}; gates {dict(gates)}; casts {casts[:5]}; casting at the start {cs}")
print('orders', n_all)
T = collections.defaultdict(collections.Counter)
for k, n in tot.items(): T[k[2]][k[0]] += n
for k, v in sorted(T.items(), key=lambda x: -sum(x[1].values())): print(f"{k:45s} failed {v['refused']+v['expired']:3d}  fired late {v['fired late']:3d}")
sys.exit()
for k, n in tot.most_common(): print(n, *k)
