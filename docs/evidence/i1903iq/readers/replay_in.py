"""replay_in.py ALL.pkl OUT.txt: the recorded pulls for replay.cpp. A member's loss at a bellow (percent of its maximum over 9 s) is the recording's median for its role with or without an own defensive standing, 10 less with a raid cooldown; at a throw the recording's mean for its role."""
import pickle, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import members as X
P = pickle.load(open(sys.argv[1], 'rb')); R = {(r['pull'], round(r['t']), r['s']): r for r in X.records(P)}
TICK = {'Tank': 3.3, 'Healer': 9.7, 'Arms': 11.0, 'Outlaw': 10.5, 'Feral': 10.0}; SPEED = {'Tank': 7.7, 'Healer': 7.5, 'Arms': 7.9, 'Outlaw': 9.3, 'Feral': 10.6}; HOME = {'Tank': 3, 'Healer': 13, 'Arms': 4, 'Outlaw': 4, 'Feral': 4}
THROW = {'Tank': 14, 'Healer': 46, 'Arms': 28, 'Outlaw': 41, 'Feral': 48}; LOSS = {'Tank': (80, 60), 'Healer': (195, 120), 'Arms': (185, 125), 'Outlaw': (165, 100), 'Feral': (180, 150)}
with open(sys.argv[2], 'w') as f:
    for i, p in enumerate(P):
        f.write(f"PULL {i} {p['dur']:.1f}\nBEL " + ' '.join(f'{b:.2f}' for b in p['bel']) + '\nMUSH ' + ' '.join(f"{m['grown']:.2f}" for m in sorted(p['mush'].values(), key=lambda m: m['grown'])) + '\n')
        for s in p['M']:
            died = max([x for x, m in p['died'] if m == s], default=9999)
            loss = [LOSS[s][bool(r and r['own'])] - (10 if r and r['raid'] else 0) for b in p['bel'] for r in [next((R[k] for k in ((i, round(b), s), (i, round(b) + 1, s)) if k in R), None)]]
            f.write(f"MEM {s} {TICK[s]} {SPEED[s]} 10 {HOME[s]} {THROW[s]} {died:.1f}\nLOSS " + ' '.join(map(str, loss)) + '\nHP ' + ' '.join(f'{x:.1f} {h:.2f}' for x, h in p['hp'][s] if x > 0) + '\n')
