"""chain.py OURS.pkl [PARTY]: the last seconds of every member that died at The Hoardmonger: its health, what struck and healed it, its orders, and the healer's casts and the party's health beside it."""
import sys, pickle, collections as C
O = pickle.load(open(sys.argv[1], 'rb')); W = float(sys.argv[3]) if len(sys.argv) > 3 else 14
SP = {250: 'Blood', 65: 'Holy', 261: 'Subtlety', 71: 'Arms', 262: 'Elemental', 268: 'Brew', 264: 'Resto', 103: 'Feral', 260: 'Outlaw'}
N = {1234681: 'RavBellow', 1235125: 'HEARTY', 1234734: 'SUPPLIES', 1234846: 'spores', 1245593: 'PUTRID', 1234021: 'Slam', 1235129: 'BoneSlam', 1235405: 'boned', 0: 'melee', 6940: 'sacrifice'}
HE = {20473: 'HShock', 85673: 'WoG', 19750: 'FoL', 82326: 'HLight', 4987: 'Cleanse', 633: 'LoH', 6940: 'BoSac', 31821: 'AuraM', 375576: 'DToll', 200652: 'Tyr', 85222: 'LoDawn', 53600: 'SotR', 35395: 'CS', 275773: 'Judg', 24275: 'HoW', 31884: 'Wings', 26573: 'Cons', 432459: 'HBulwark', 432472: 'SWeapon', 498: 'DProt', 642: 'DShield', 1022: 'BoP', 114165: 'HPrism', 216331: 'Crusader', 156322: 'EF', 415091: 'SotR', 148039: 'BarrierF', 210294: 'DFavor', 7328: 'REZ', 391054: 'REZ', 20594: 'Stoneform'}
for p in O:
    if len(sys.argv) > 2 and sys.argv[2] and not p['party'].startswith(sys.argv[2]): continue
    nm = {n: SP[p['mem'][g][2]] for g, n in p['names'].items()}; gs = {g: SP[v[2]] for g, v in p['mem'].items()}; ho = [g for g, s in gs.items() if s in ('Holy', 'Resto')][0]
    hp = C.defaultdict(list); isdead = {}
    for e in p['ev']:
        d = e[6]
        if e[2] == 'damage' and e[3] == 'taken': hp[e[1]].append((e[0], 100 * max(d['hp'] - d['health_removed'] + d.get('own_absorbed', 0), 0) / d['max_hp']))
        elif e[2] == 'heal' and e[3] == 'done':
            for g, n in p['names'].items():
                if n == d['target']: hp[g].append((e[0], d['target_hp_pct']))
        elif e[3] == 'died': hp[e[1]].append((e[0], 0))
        elif e[3] == 'revived': hp[e[1]].append((e[0], 35))
    at = lambda g, t: next((h for x, h in reversed(hp[g]) if x <= t), 100)
    for D in [e for e in p['ev'] if e[2] == 'death' and e[3] == 'died']:
        t0, g = D[0], D[1]; print(f"\n#### {p['party']} pull {p['enc']} {p['res']}: {gs[g]} dies at {t0:.1f} s"); rows = []
        for e in p['ev']:
            if not t0 - W <= e[0] <= t0 + .05: continue
            d = e[6]; t = e[0] - t0
            if e[1] == g and e[2] == 'damage' and e[3] == 'taken' and (d['damage'] or d['absorbed']):
                rows.append((t, f"      {N.get(d['spell'], d['spell'])} -{100*(d['health_removed']-d.get('own_absorbed',0))/d['max_hp']:.0f}% (abs {100*d['absorbed']/d['max_hp']:.0f}%) hp {100*d['hp']/d['max_hp']:.0f}"))
            elif e[2] == 'heal' and e[3] == 'done' and nm.get(d['target']) == gs[g] and d['effective'] > 25000: rows.append((t, f"      + {gs.get(e[1])} heal {d['spell']} {100*d['effective']/d['target_max_hp']:.0f}%"))
            elif e[1] == g and e[3] in ('defensive_order', 'defensive') : rows.append((t, f"      own {e[3]} {d.get('spell')} {d.get('spell_name','')}"))
            elif e[1] == g and e[2] == 'consumable': rows.append((t, f"      consumable {e[3]} {d.get('name', d.get('why'))} {d['category']}"))
            elif e[1] == g and e[3] == 'defensive_hit': rows.append((t, f"      dhit {N.get(d['driver_spell'])} proj {d['projected_pct']:.0f} {d['none_why']} {d['spell']} {d['order_state']}"))
            elif e[3] == 'external_wait' and nm.get(d['target']) == gs[g]: rows.append((t, f"      ext wait {d['why']} {d['need']} {N.get(d['driver_spell'])} proj {d['projected_pct']:.0f} in {d['cross_in_ms']}"))
            elif e[1] == ho and e[2] == 'rotation' and e[3] == 'cast_verified': rows.append((t, f"  H {HE.get(d['spell'], d['spell'])} > {nm.get(d['target'], d['target'][:12])}"))
            elif e[1] == ho and e[2] == 'heal' and e[3] == 'cast': rows.append((t, f"  h {HE.get(d['spell'], d['spell'])} > {nm.get(d['target'])} now {d['now_pct']:.0f} proj {d['projected_pct']:.0f}"))
            elif e[2] == 'controller' and e[3] == 'order' and d['kind'] == 'soak' and e[1] == g: rows.append((t, f"      soak {d['state']} {d['reason']} {d.get('distance',0):.0f} yd lowest {d.get('lowest_pct',0):.0f}"))
            elif e[2] == 'controller' and e[3] == 'order' and d['kind'] != 'soak' and d['kind'] != 'interrupt' and d['state'] in ('issued', 'landed', 'refused', 'expired'): rows.append((t, f"      order {d['kind']} {d['bot'][-3:]} {nm.get(d['bot'])} {d['spell_name']} {d['state']} {d['reason']}"))
        last = None
        for t, r in sorted(rows, key=lambda x: x[0]):
            s = int(t // 1)
            if s != last: last = s; print(f" {t:6.1f} [" + ' '.join(f'{n[:4]} {at(q, t0 + t - .01):.0f}' for q, n in gs.items()) + ']')
            print(f' {t:6.1f}', r)
