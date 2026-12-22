"""spells_out.py DB[:RUN,..] ...: each stay of a melee dealer out of reach (no creature within 7 yd, two samples and more) from 10 s after the first gather's stand:
what began it - the escape before it, by whether its spot kept the victim's reach (`hold_relaxed`) -, how far the spot lay from the nearest creature, how long it took,
who owned the member's movement, and what its posture said."""
import sys, pathlib
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json, collections as C
S_ = C.defaultdict(list); own = C.defaultdict(C.Counter); post = C.defaultdict(C.Counter); escs = C.Counter(); show = []
for spec in ARGS:
    O = M.Ours(spec)
    for P in O.parties(24):
        tank = P.tank(); ch = [(c, e) for c, e in sorted(P.chains().items(), key=lambda x: x[1]["begin"] or 0) if e["stand"]]
        if not ch: continue
        c, e = ch[0]; S = e["stand"]; W1 = S + 45000; mem = list(P.members)
        R = [(t, g, f, y, x, yy, json.loads(p)) for t, g, f, y, x, yy, p in O.q(f"select t, guid, feature, type, x, y, payload from event where guid in ({','.join(map(str, mem))}) and run_id=? and t between ? and ? order by t, id", P.run, S - 6000, W1)]
        packs = [(t, [tuple(float(v) for v in u.split(":")[:4]) for u in d["units"].split(";") if u]) for t, h, f, y, _, _, d in R if h == tank and f == "pull" and y == "stand_pack" and t >= S + 10000 and d["chain"] == c]
        for g in mem:
            if g == tank or not P.members[g]["spec"].startswith(MELEE): continue
            mine = [r for r in R if r[1] == g]; pos = [(r[0], r[4], r[5]) for r in mine if r[4] is not None]; cur = []; stays = []
            for t, U in packs:
                i = bisect.bisect_left(pos, (t,)); q = min(pos[max(0, i - 1):i + 1], key=lambda q: abs(q[0] - t), default=None)
                if len(U) < 3 or not q or abs(q[0] - t) > 700: continue
                near = min(math.dist(q[1:3], u[1:3]) for u in U)
                if near > 7: cur.append((t, near, U))
                elif cur: stays.append(cur); cur = []
            if cur: stays.append(cur)
            for s in stays:
                a, b = s[0][0], s[-1][0]; hz = [r for r in mine if r[2] == "avoid" and r[3] == "hazard" and a - 2500 <= r[0] <= a + 250 and r[6].get("chosen") not in (None, "refused")]
                k = "no escape in the 2.5 s before"
                if hz:
                    d = hz[-1][6]; sp = min(math.dist((d["spot_x"], d["spot_y"]), u[1:3]) for u in s[0][2]); k = f"escape, {'left the reach' if d.get('hold_relaxed') else 'kept the reach'}, spot {'over' if sp > 7 else 'within'} 7 yd of a creature"
                S_[k].append((b - a) / 1000 + 0.5); w = [r for r in mine if a - 1500 <= r[0] <= b]; o = [r[6].get("owner") + "/" + r[6].get("caller", "") for r in w if r[2] == "owner" and r[3] == "claim"]
                own[k][o[-1] if o else "-"] += (b - a) / 1000 + 0.5
                for r in w:
                    if r[2] == "spacing" and r[3] == "posture": post[k][r[6].get("what")] += 1
                show.append(((b - a) / 1000 + .5, O.label, P.run, P.suffix, P.members[g]["name"], g, a, round(s[0][1]), k))
            for r in mine:
                if r[2] == "avoid" and r[3] == "hazard" and r[6].get("spell_id") == TICK and r[6].get("chosen") not in (None, "refused") and r[0] >= S + 10000: escs[bool(r[6].get("hold_relaxed"))] += 1
print("escapes from Rotten Ground from 10 s on: spot outside the victim's reach", escs[True], "inside", escs[False]); T_ = sum(map(sum, S_.values()))
for k, v in sorted(S_.items(), key=lambda x: -sum(x[1])): print(f"{k}: {len(v)} stays, {sum(v):.0f} s ({sum(v) / T_:.0%}), median {med(v):.1f} s, longest {max(v):.1f}\n    movement of {own[k].most_common(7)}\n    posture {post[k].most_common(8)}")
for r in sorted(show, reverse=True)[:14]: print(r)
