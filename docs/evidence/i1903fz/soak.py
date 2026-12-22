"""The mushrooms and Bonespikes of one fight, n replays at once, in 0.1 s steps: where each mushroom falls, who is sent to it, the walk, the touch, the stacks with their ticks and cures, a burst after 12 s,
and the spikes met on the walks.  Members 0-3 are Resto, Feral, Arms, Outlaw, 4 the tank.  Assumptions: README.md, section 5."""
import numpy as np
DT = .1; TANK = 4; SPEED = np.array([7.0, 9.0, 7.7, 8.0, 7.7]); ROOM = 31.0
SPEED_IN = .62; REACT = .5; TOUCH = 3.2                      # half the walks run over other areas or bend; turn and start; touched from here
SPIKE_YD = dict(old=0.10, straight=0.055, round=0.018)       # spikes met a yard walked in the cone: the wide old spikes (assumed); the new field straight through (field.cpp) and gone round (field.cpp gives 0.004; more here, a bot is pushed, late and served)
class Soak:
    def __init__(self, rng, n, supplies, piles, rule="old", places="room", spikes="round", cure="code", heal_home=10., cfg=None):
        self.pick = np.random.default_rng((cfg or {}).get('draw', 0)); self.r, self.n, self.rule, self.places, self.spikes, self.cure = rng, n, rule, places, spikes, cure; self.cfg = cfg or {}
        self.sup, self.bone = supplies, piles[0] if piles else 1e9; self.two = piles[2] if len(piles) == 3 else 1e9
        self.home = np.array(self.cfg.get('place') or [[-heal_home, 0], [-4, -3], [-4, 3], [-5, 0], [3, 0]], float); self.boss = np.zeros((n, 2)); self.pos = np.tile(self.home, (n, 1, 1)); self.tgt = np.full((n, 5), -1); self.since = np.zeros((n, 5))
        self.st = np.zeros((n, 5)); self.tick = np.full((n, 5), 1e9); self.end = np.zeros((n, 5)); self.ready = np.zeros((n, 3)); self.pct = np.full((n, 2), 1e9); self.pct[:, 1] = 0
        self.m = None; self.stats = dict(tick=np.zeros(5), touch=np.zeros(5), away=np.zeros(5), spike=np.zeros(5), burst=0, walk=np.zeros(5), top=np.zeros(5), wait=[]); self.cone = np.zeros(n)
    def next_hit(self, t): return next((h - t for h in self.hits if h >= t), 99)
    def spawn(self, a, dead):
        k = 12 if a > self.two else 6; n = self.n; land = np.array([a + 1.1 * (i // (k // 6) + 1) + 1.0 for i in range(k)])
        off = self.r.random(n) < .34; ang = self.r.uniform(0, 6.283, n); self.boss = np.where(off[:, None], 21 * np.c_[np.cos(ang), np.sin(ang)], 0); self.cone = self.r.uniform(-np.pi, np.pi, n)
        if self.places == "room": r, f = ROOM * np.sqrt(self.r.random((n, k))), self.r.uniform(0, 6.283, (n, k)); xy = np.stack([r * np.cos(f), r * np.sin(f)], -1)
        else:
            who = self.r.integers(0, 5, (n, k)); r, f = self.r.uniform(6, 12, (n, k)), self.r.uniform(0, 6.283, (n, k)); xy = np.take_along_axis(self.pos, who[..., None], 1) + np.stack([r * np.cos(f), r * np.sin(f)], -1)
        self.m = dict(land=land, xy=xy, up=np.ones((n, k), bool), given=np.zeros((n, k), bool)); self.tgt[:] = -1
    def cost(self, j, t, hp, loss):
        """n x 5: what the mushroom costs each member under the rule; inf when it cannot go."""
        d = np.hypot(*(self.pos - self.m["xy"][:, j][:, None]).transpose(2, 0, 1)); left = self.m["land"][j] + 12 - t; reach = d <= TOUCH + SPEED * SPEED_IN * max(0, left - REACT); s = np.where(self.end > t, self.st, 0); q = self.cfg
        if self.rule == "old":                                  # the fewest stacks, then the nearest; the tank first within 12 yd and 7 stacks
            c = s * 1000 + d; c[:, TANK] = np.where(d[:, TANK] <= 12, 0, 1e6); low = np.where(reach[:, :4], s[:, :4], 99).min(1); c[:, TANK] = np.where((d[:, TANK] <= 12) & (s[:, TANK] <= low + 7), -1, 1e6)
        elif self.rule == "ref":                                # as the +20 references share them out
            c = self.pick.random((self.n, 5)) / np.array([.26, .09, .09, .09, .47])
        elif self.rule == "sweep" and q.get("plain", 1):         # the planner's: the stacks it would then carry over the square of its health, and the walk
            h = np.concatenate([hp, np.full((self.n, 1), q.get("tank_hp", .65))], 1); c = (s + 1) / np.maximum(.1, h) ** 2 + q.get("yard", .03) * d
        else:                                                   # what a new touch adds: a stack for 12 s, the stacks it already has renewed; over the health it has to spare
            ticks = np.clip((self.end - t) / 2, 0, 6) * (s > 0); add = (s + 1) * 6 - s * ticks; cured = q.get("cured", .55)
            per = np.concatenate([np.broadcast_to(self.share, (self.n, 4)), np.full((self.n, 1), q.get("tank_tick", .065))], 1); room = np.maximum(q.get("floor", .08), np.concatenate([hp - loss * q.get("next", 1), np.full((self.n, 1), q.get("tank_hp", .65))], 1))
            c = add * per * (1 - cured * (s > 0)) / room ** q.get("pow", 1) + q.get("yard", .01) * d + np.array(q.get("job", [0, .05, .05, .05, 0.])) + q.get("clean", .10) * (s == 0)
            c[:, TANK] += np.where(s[:, TANK] >= q.get("cap", 7), 5, 0)
        if q.get('jitter'): c = np.where(c < 0, c, c * self.pick.uniform(1 - q['jitter'], 1 + q['jitter'], c.shape))
        return np.where(reach, c, np.inf)
    def sweep(self, t, k):
        """(n x k the mushrooms the tank gets to in turn, nearest first, before each bursts; n x k the one it goes to now)."""
        m, q, n, idx = self.m, self.cfg, self.n, np.arange(self.n); mine = np.zeros((n, k), bool); now = np.zeros((n, k), bool)
        at = self.pos[:, TANK].copy(); clock = np.full(n, t); busy = self.tgt[:, TANK] >= 0; j = np.maximum(self.tgt[:, TANK], 0); d = np.hypot(*(m["xy"][idx, j] - at).T); clock += np.where(busy, d / (SPEED[TANK] * .8), 0); at = np.where(busy[:, None], m["xy"][idx, j], at)
        free = np.where((self.tgt[:, :4] < 0) & self.live[:, :4], 1., 0.); far4 = np.hypot(*(m["xy"][:, :, None] - self.pos[:, None, :4]).transpose(3, 0, 1, 2)); back = np.where(free[:, None] > 0, far4 / (SPEED[:4] * SPEED_IN), 9).min(2) + REACT + q.get("spare", 1.0)
        left = q.get("cap", 6) - np.where(self.end[:, TANK] > t, self.st[:, TANK], 0) - busy; mine[idx[busy], j[busy]] = True
        for step in range(q.get("ahead", 6)):
            d = np.hypot(*(m["xy"] - at[:, None]).transpose(2, 0, 1)); seen = (m["land"] <= t)[None] & m["up"] & ~m["given"] & ~mine
            when = clock[:, None] + REACT * .6 + np.maximum(0, d - TOUCH) / (SPEED[TANK] * .8); fits = seen & (when < m["land"][None] + 12 - np.where(t > m["land"][None] - 1, back if q.get("dyn") else q.get("spare", 1.0), 0)) & (d < q.get("far", 40)); key = np.where(fits, d, 1e9); w = key.argmin(1); ok = (key[idx, w] < 1e8) & (left > 0)
            if not ok.any(): break
            mine[idx[ok], w[ok]] = True
            if step == 0: f = ok & ~busy; now[idx[f], w[f]] = True
            clock = np.where(ok, when[idx, w], clock); at = np.where(ok[:, None], m["xy"][idx, w], at); left = left - ok
        return mine, now
    def step(self, t, hp, alive, loss=0.):
        """The stacks that tick on the four now, Bonespiked hits on them, bursts on everybody."""
        n = self.n; out = np.zeros((n, 5)); hits = np.zeros((n, 5)); burst = np.zeros(n)
        live = np.concatenate([alive, np.ones((n, 1), bool)], 1); full = alive.all(1); self.live = live
        for a in self.sup:
            if abs(t - a) < DT / 2: self.spawn(a, live)
        if self.m is not None:
            m = self.m; k = len(m["land"]); idx = np.arange(n)
            if int(round(t / DT)) % 3 == 0:
                mine = self.sweep(t, k) if self.rule == "sweep" else None
                for j in range(k):
                    if t < m["land"][j] or t > m["land"][j] + 12: continue
                    need = m["up"][:, j] & ~m["given"][:, j]
                    if not need.any(): continue
                    q_ = self.cfg
                    if mine is not None:
                        go = need & mine[1][:, j]; self.tgt[idx[go], TANK] = j; self.since[idx[go], TANK] = t; m["given"][idx[go], j] = True; need &= ~mine[0][:, j] | (t > m["land"][j] + q_.get("patience", 99))
                        if not need.any(): continue
                    if self.cfg.get('wait') and t < m["land"][j] + 12 - self.cfg['wait'] and self.next_hit(t) < min(self.cfg.get('before', 6), m["land"][j] + 12 - self.cfg['wait'] - t): continue
                    c = np.where((self.tgt < 0) & live, self.cost(j, t, hp, loss), np.inf); c[:, TANK] = np.where(mine is None, c[:, TANK], np.inf); who = c.argmin(1); ok = need & np.isfinite(c[idx, who])
                    if self.rule == "new" and self.cfg.get("hold"):       # the best member is busy: wait for it while there is time
                        best = np.where(live, self.cost(j, t, hp, loss), np.inf); w = best.argmin(1); ok &= ~((self.tgt[idx, w] >= 0) & (best[idx, w] + self.cfg["hold"] < c[idx, who]) & (m["land"][j] + 12 - t > self.cfg.get("hold_s", 7)))
                    if mine is not None: ok &= who != TANK
                    self.tgt[idx[ok], who[ok]] = j; self.since[idx[ok], who[ok]] = t; m["given"][idx[ok], j] = True
            busy = self.tgt >= 0; goal = np.where(busy[..., None], m["xy"][idx[:, None], np.maximum(self.tgt, 0)], self.boss[:, None] + self.home); v = goal - self.pos; d = np.hypot(v[..., 0], v[..., 1])
            go = np.where(busy & (t - self.since < REACT), 0, np.minimum(d, SPEED * DT * np.where(busy, .85, 1.0))) * live; self.pos += v / np.maximum(d, 1e-6)[..., None] * go[..., None]
            rel = self.pos; th = np.arctan2(rel[..., 1], rel[..., 0]) - self.cone[:, None]; incone = (np.cos(th) > .5) & (t > self.bone + 5)
            hits = self.r.random((n, 5)) < SPIKE_YD[self.spikes] * go * incone * (busy | (d > 2)); self.stats["walk"] += (go * busy).sum(0) / n; self.stats["away"] += ((np.hypot(*(self.pos - self.boss[:, None] - self.home).transpose(2, 0, 1)) > 6) & live).sum(0) * DT / n
            dist = np.where(busy, np.hypot(*(self.pos - m["xy"][idx[:, None], np.maximum(self.tgt, 0)]).transpose(2, 0, 1)), 99)
            for i in range(5):
                got = busy[:, i] & (dist[:, i] <= TOUCH) & live[:, i]; r = idx[got]
                if not len(r): continue
                j = self.tgt[r, i]; fresh = m["up"][r, j]; r = r[fresh]; m["up"][r, j[fresh]] = False; self.tgt[idx[got], i] = -1; new = self.st[r, i] == 0
                self.tick[r[new], i] = t; self.st[r, i] += 1; self.end[r, i] = t + 12; self.stats["touch"][i] += len(r) / n
            lost = (self.tgt >= 0) & ~live
            for i in range(5): r = idx[lost[:, i]]; m["given"][r, self.tgt[r, i]] = False; self.tgt[r, i] = -1
            for j in range(k):
                gone = m["up"][:, j] & (t >= m["land"][j] + 12)
                if gone.any(): m["up"][gone, j] = False; burst += gone; self.stats["burst"] += (gone & full).sum() / n; self.st[gone] += 1; self.tick[gone] = np.minimum(self.tick[gone], t); self.end[gone] = t + 12; g = self.tgt == j; self.tgt[g & gone[:, None]] = -1
        self.st[~live] = 0; due = (self.st > 0) & (self.tick <= t + 1e-6); out = self.st * due; self.tick[due] += 2
        off = (self.st > 0) & (t >= self.end); self.st[off] = 0; self.tick[self.st == 0] = 1e9
        # cures: Detox (tank), Remove Corruption (Feral), Poison Cleansing Totem (healer): one after another, the one that ends soonest first
        idx = np.arange(n); bearers = (self.st > 0).sum(1)
        go = (bearers >= 2) & (self.ready[:, 2] <= t) & alive[:, 0]; self.ready[go, 2] = t + 120; self.pct[go, 0] = t + 1.5; self.pct[go, 1] = t + 6
        base = -self.st * 100 + self.end - t if self.cure == "stacks" else self.end + (np.arange(5) == TANK) * (100 if self.cure == "four" else 0) if self.cure != "loss" else -self.st * np.clip((self.end - t) / 2, 0, 6) * np.array([1.15, 1.35, 1.25, 1.25, self.cfg.get("tank_cure", .7)])
        if self.cure == "code":                                 # BotDispelPlanner InOrder: losses of 20% or more first, the bearer left with the least first; then the oldest
            per = np.concatenate([np.broadcast_to(self.share, (n, 4)), np.full((n, 1), self.cfg.get("tank_tick", .065))], 1); lose = self.st * np.ceil(np.maximum(0, self.end - t) / 2) * per
            left = np.concatenate([hp, np.full((n, 1), self.cfg.get("tank_hp", .65))], 1) - lose; q = self.cfg; heavy = lose >= q.get("heavy", .2); light = {"age": self.end, "loss": 1 - lose, "tank": self.end + 1000 * (np.arange(5) == TANK), "tankloss": 1 - lose + 10 * (np.arange(5) == TANK)}[q.get("light", "age")]
            base = np.where(heavy, left - 100, light)
        key = np.where(self.st > 0, base, 1e9)
        go = (self.pct[:, 0] <= t) & (bearers > 0); w = key.argmin(1); self.st[idx[go], w[go]] = 0; self.pct[go, 0] += 1.5; self.pct[self.pct[:, 0] > self.pct[:, 1], 0] = 1e9; key[idx[go], w[go]] = 1e9
        for c in (0, 1):
            can = (self.ready[:, c] <= t) & (key.min(1) < 1e8) & (self.r.random(n) < .15) & (alive[:, 1] if c else True); w = key.argmin(1); self.st[idx[can], w[can]] = 0; self.ready[can, c] = t + 8; key[idx[can], w[can]] = 1e9
        self.tick[self.st == 0] = 1e9; self.stats["tick"] += out.sum(0) / n; self.stats["spike"] += hits.sum(0) / n; self.stats["top"] = np.maximum(self.stats["top"], np.quantile(self.st, .95, axis=0))
        return out[:, :4], hits[:, :4], burst, self.pos
