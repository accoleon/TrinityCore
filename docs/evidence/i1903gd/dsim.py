"""dsim.py: i1903fs's replay (sim.py) with the healer's damage counted and her walks kept.
Added: a cast with a cast time waits while she walks (as the engine skips it), Flame Shock ticks and Lava Surge as spell_sha_lava_surge rolls them, damage of each
damage spell at the amounts of amounts.txt (ours, Lava Burst with the critical chance in its damage), Blood Fury. The victim of a trash gather dies every 25 s on average.
Paths: GD_EV the evidence directory, GD_RD the rotations directory."""
import sys, os, bisect, random, re, collections
HERE = os.path.dirname(os.path.abspath(__file__)); EV = os.environ.get('GD_EV', os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, EV + '/i1903fs'); import sim
sim.RD = os.environ.get('GD_RD', EV + '/../../contrib/bots/rotations/')
sim.KNOWS |= {77756, 33697}; sim.CD[33697] = (120, 1)
# the imbues are up and a damage spell is none; `not poison_class_up(x)` and `not heal_not_needed(x)` hold (i1903fs's text for these three made every plain
# damage row false, so its healer stood idle where ours attacks)
sim.FN['target_aura_remaining'] = 'S.taurarem'; sim.FN['weapon_imbued'] = 'S.imbued'; sim.FN['poison_class_up'] = sim.FN['heal_not_needed'] = 'S.never'
LVB = 1.40 if not os.environ.get('GD_LVB') else float(os.environ['GD_LVB'])
CRIT = .40; K = 1e3
AMT = {51505: 59.3 * LVB, 188443: 52.4, 188196: 74.0, 'fs': 11.5, 'tick': 4.5}
CT = {1064, 8004, 188443, 188196, 51505}; DMGS = {188443, 188196, 51505, 470411}
Rows = sim.Rows
class Sim(sim.Sim):
    def __init__(S, g, rows, **k):
        super().__init__(g, rows, **k); S.dmg = collections.Counter(); S.fst = None; S.norm = 0; S.surge = 0; S.mv = set(g.get('moving', ())); S.vic = 1e9; S.boss = g.get('draw') == -1; S.crng = random.Random(k.get('seed', 0) + 7); S.fsup = 0; S.last = 0; S.dcast = collections.Counter(); S.need_s = collections.Counter()
        if S.boss: S.gather0 = 1
        S.moving = False
    def taurarem(S, s): return int(1000 * max(0, S.auras.get(s, 0) - S.now))
    def never(S, *a): return False
    def imbued(S, s): return s in (382021, 457481, 462854)
    def taura(S, T): b = super().taura(T); return lambda s, left=0: S.aura(188389) if s == 188389 else b(s, left)
    def dot(S, s): return S.auras.get(s, 0) - S.now > 5.4
    def hit(S, sp, a, n=1, crit=None):
        for _ in range(n): S.dmg[sp] += a * K * (2.07 if crit or S.crng.random() < CRIT else 1) * (1.04 if S.aura(33697) else 1)
    def fire(S, sp):
        n = S.enem(); S.dcast[sp] += 1
        if sp == 188443: S.hit(sp, AMT[sp], min(3, max(1, n)))
        elif sp == 51505: S.hit(sp, AMT[sp], 1, S.aura(188389))
        elif sp == 188196: S.hit(sp, AMT[sp])
        elif sp == 470411:
            S.hit(sp, AMT['fs']); S.fst = S.fst or S.now + 1.6; S.vic = 1e9 if S.boss else S.now + S.crng.expovariate(1 / 25)
    def cast(S, sp, T):
        if sp == 33697: S.cdr[33697] = [S.now + 120]; S.auras[33697] = S.now + 15; S.dcast[sp] += 1; return 0.
        if sp == 51505 and S.aura(77762) and not S.aura(378081):
            S.auras.pop(77762); S.cnt[sp] += 1; S.dcast['surge'] += 1; S.cdr[51505] = [S.now + 8]; S.fire(sp); return 1.22
        d = super().cast(sp, T)
        if sp in DMGS: S.fire(sp)
        if sp == 51505: S.cdr[51505] = [S.now + 8 + 1.6]
        if sp == 470411: S.auras[188389] = S.now + min(23.4, 18 + max(0, S.oldfs - S.now))
        return d
    def tick(S):
        if S.vic <= S.now: S.auras.pop(188389, None); S.vic = 1e9; S.fst = None
        while S.fst is not None and S.fst <= S.now:
            if S.auras.get(188389, 0) < S.fst: S.fst = None; break
            S.hit('tick', AMT['tick']); S.norm += 1; S.fst += 1.6; S.fsup += 1.6
            if S.norm >= 6 and S.crng.random() < 1 - .9 ** S.norm: S.norm = 0; S.surge += 1; S.auras[77762] = S.now + 10; S.cdr[51505] = []
    def dead_s(S): return min(S.dead.values()) if S.dead else 1e9
    def choose(S):
        S.moving = int(S.now * 2) in S.mv; S.oldfs = S.auras.get(188389, 0)
        for sp, kind, g, te, l in S.R:
            if S.moving and sp in CT and not S.aura(378081) and not S.aura(79206) and not (sp == 51505 and S.aura(77762)): continue
            if sp in DMGS and S.enem() == 0: continue
            T = None
            if kind == 'P':
                m = re.search(r'target_(?:projected_)?hp_pct <= (\d+)', l); T = S.party(int(m.group(1)) if m else 100)
                if T is None: continue
            if eval(g, {'S': S, 'T': T}):
                if not S.ready(sp): continue
                x = eval(te, {'S': S, 'T': T})
                if x is None: continue
                S.rows_used[l[:150]] += 1; return sp, x
        return None
    def maura(S, m, s, left=0):
        S.tick() if m == S.h else None; return super().maura(m, s, left)
_run = sim.Sim.run
def play(g, rows, end=None, **k):
    s = Sim(g, rows, **k); lr = s.R
    # ticks run on every step: `stand` is written once a step
    return _run(s, end)
Sim.stand = property(lambda S: S.__dict__.get('_st', 0), lambda S, v: (S.__dict__.__setitem__('_st', v), S.tick() if hasattr(S, 'vic') else None)[0])
