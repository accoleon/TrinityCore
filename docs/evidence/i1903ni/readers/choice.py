"""choice.py OURS.pkl ENC FROM TO: each heal choice with what the healer's projection held for every member at that moment."""
import sys, pickle
O = pickle.load(open(sys.argv[1], 'rb')); enc, a, b = int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
SP = {250: 'Bl', 65: 'Ho', 261: 'Su', 71: 'Ar', 262: 'El'}
for p in O:
    if p['enc'] != enc: continue
    nm = {n: SP[p['mem'][g][2]] for g, n in p['names'].items()}; ho = [g for g, v in p['mem'].items() if v[2] == 65][0]; row = {}; last = -9
    for e in p['ev']:
        if not a <= e[0] <= b: continue
        d = e[6]
        if e[1] == ho and e[3] == 'projection':
            if e[0] - last > .02: print(); last = e[0]
            print(f"{e[0]:7.2f}    P {nm[d['member']]} now {d['now_pct']:3.0f} proj {d['projected_pct']:4.0f} loss {d['loss_pct']:3.0f} rand {d.get('random_hit_pct',0):.0f} rate {d['rate_loss_pct']:.0f} due {d['due_pct']:.0f} cast {d['cast_pct']:.0f} per {d['periodic_pct']:.0f} healrate {d['heal_rate_pct_per_sec']:.0f} ahead {d['look_ahead_ms']} share {d['health_share']:.2f}/{d['health_share_other']:.2f}")
        elif e[1] == ho and e[2] == 'heal' and e[3] in ('cast', 'nothing'): print(f"{e[0]:7.2f} H {e[3]} {d.get('spell')} > {nm.get(d.get('target'))} now {d.get('now_pct',0):.0f} proj {d.get('projected_pct',0):.0f} band {d.get('band_pct')} {d.get('predicted','')[:140]} {d.get('incoming','')} {d.get('reason','')}")
        elif e[1] == ho and e[2] == 'rotation' and e[3] in ('cast_verified', 'dispel_cast', 'stop_cast', 'cast_refused', 'interrupt'): print(f"{e[0]:7.2f}   . {e[3]} {d.get('spell')} {nm.get(d.get('target'), d.get('target'))} {d.get('result','')} {d.get('why','')}")
        elif e[3] == 'taken' and e[2] == 'damage' and d['damage'] > .1 * d['max_hp']: print(f"{e[0]:7.2f}         * {SP[p['mem'][e[1]][2]]} struck {d['spell']} {100*d['damage']/d['max_hp']:.0f}% of hp {100*d['hp']/d['max_hp']:.0f}")
