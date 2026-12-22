"""beside.py: what `BotPrepOrders::NextBeside` and `BotGatherCapacity::FitsBeside` answer at a recorded second, with the server's own projection (../i1903fv's cast library).
Rows: the seed's spike of one creature with the damage a second learned by then (run i1903gf's fix makes the learned spike one creature's); as_read=True: the learned spike as the server read it."""
import bisect, math, os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path[:0] = [str(HERE), str(HERE.parent / "i1903fv")]
import castlib as C, state as S
from castlib import P
G, T, K, H, M_, Y = 241813, 241814, 241816, 245855, 241808, 241809
SEED = {M_: (165629, 0, 0), Y: (37504, 0, 0), G: (87965, 17949, 517e3), T: (49563, 0, 618e3), K: (78086, 104253, 996e3), H: (163490, 153689, 1337e3), 245567: (0, 0, 0), 245752: (78086, 104253, 996e3)}
C.BASEHP.setdefault(245752, C.BASEHP[K]); C.BASEHP.setdefault(245567, 6.5e6)
MAXHP = {"Viad": 1.464e6, "Saed": 1.05e6, "Tret": 1.099e6, "Tufl": 1.042e6, "Kuko": 1.146e6}
SEEDDMG = 721939.7 / 1.4; LINK = 10; REACH = 80
PARTIES = S.parties()
LEARNED = {}
for q in PARTIES.values():
    for s, d in q.p["capacity"]:
        if d["result"] == "incoming": LEARNED.setdefault((d["entry"], d["key_level"]), []).append((q.p["t0"] / 1000 + s, d["row_tank_dps"], d["row_other_dps"], d["row_other_spike"]))
for v in LEARNED.values(): v.sort()
_set = [None]


def rows(q, t, as_read):
    """Sets the library to the key level, the rows and the health of the second."""
    lvl = q.p["level"]; k = 1.1 ** (lvl - 24)
    if _set[0] != lvl: C.setup(lvl); _set[0] = lvl
    for e, (a, b, c) in SEED.items():
        a, b, c = a * k, b * k, c * k
        l = LEARNED.get((e, lvl), []); i = bisect.bisect_right(l, (q.p["t0"] / 1000 + t,)) - 1
        if i >= 0: _, a, b, x = l[i]; c = x if as_read else c
        P.ROWS[e] = [a, b, c or 10 * b]


def model(q, t):
    l = [d for s, d in q.learn if s <= t]
    if not l: return dict(d1=SEEDDMG * 1.4, a=.6, rt=.28, ro=1.0, heal=201535, draw=13.0, ot=1.0, oo=1.0)
    d = l[-1]; return dict(d1=SEEDDMG * d["damage_mult"], a=d["aoe_exp"], rt=d["tank_reach"], ro=d["other_reach"], heal=d["party_heal"] * d["scale"], draw=d["draw_s"], ot=d.get("tank_own", 1.0), oo=d.get("other_own", 1.0))


def project(q, t, fighting, pack, as_read=False, heal=1.0, full=False):
    """(kill s or None, second a member ends or None, its index): fighting creature guids at their health now, pack spawns at full health."""
    rows(q, t, as_read); m = model(q, t); tg = []
    for u in fighting:
        e = q.cr[u]["entry"]
        if e in P.HP: tg.append((min(P.HP[e], q.health(u, t, P.HP[e])), e, 0, 1))
    tg += [(P.HP[S.SP[s][0]], S.SP[s][0], 0) for s in pack if S.SP[s][0] in P.HP]
    live = [g for g in q.p["members"] if not any(a <= t < b for a, b, x in q.dead if x == g)]; live.sort(key=lambda g: g != q.p["tank"])
    body = [(g == q.p["tank"], MAXHP[q.p["members"][g][:4]] * (1 if full else max(.01, q.member(g, t))), MAXHP[q.p["members"][g][:4]], m["rt"] if g == q.p["tank"] else m["ro"] / max(1, len(live) - 1), m["ot"] if g == q.p["tank"] else m["oo"]) for g in live]
    if not tg: return 0, None, 0
    r = P.project("cast", tg, body, m["draw"] if pack else 0, m["d1"], m["a"], False, 1.0, .5, m["heal"] * heal); _set[0] = None
    return r[0], r[1], ("t" if r[2] == 0 else "d") if r[1] is not None else ""


def comes(q, t, spawns, pos):
    """The pack a pull of the nearest of `spawns` brings, and its distance."""
    f = {q.cr[u]["spawn"] for u in q.fighting(t)}
    alive = [s for s, (e, x, y) in S.SP.items() if e in P.HP and s not in f and q.killed.get(s, 1e9) > t]
    d = lambda s: math.dist(pos, S.SP[s][1:]); seed = min(spawns, key=d); pack = [seed]
    for a in pack:
        pack += [s for s in alive if s not in pack and math.dist(S.SP[a][1:], S.SP[s][1:]) <= LINK]
    return pack, d(seed)


def ask(q, t, reach=REACH, ahead=2, as_read=False, **kw):
    """-> (answer, details): 'fits' with the pull, or why the first pulls were refused."""
    F = q.fighting(t); pos = q.where(q.p["tank"], t); pend = q.pending(t)
    if not pend: return "no route pull left", None
    why = []
    for n, l in pend[:ahead]:
        if n in S.CARRIED: why.append(("next is carried into the boss", n)); break
        pack, yd = comes(q, t, l, pos)
        if yd > reach: why.append((f"farther than {reach} yd", (n, round(yd)))); continue
        r = project(q, t, F, pack, as_read, **kw)
        if r[0] is not None and r[1] is None: return "fits", (n, len(pack), round(yd), len(F), r[0])
        why.append(("the projection ends a member", (n, len(pack), len(F), r[1], r[2])))
    return why[-1][0] if len({w[0] for w in why}) == 1 else " + ".join(dict.fromkeys(w[0] for w in why)), why
