"""pack_by_second.py DB:RUN ...: first gathers, the share of the pack within 8 yd of its median place, by 5-s bucket from the stand (0-60 s), all parties pooled; and the deaths of the run with the party's second from its last stand."""
import sys, pathlib
src = pathlib.Path(__file__).with_name("refs.py").read_text().split("def load(")[0]; ARGS = sys.argv[1:]; sys.argv = sys.argv[:1]; exec(src)
import json, collections as C, statistics as st
for spec in ARGS:
    O = M.Ours(spec); b = C.defaultdict(list); deaths = []
    for P in O.parties(24):
        ch = sorted((e["stand"], c) for c, e in P.chains().items() if e["stand"]); S, c = ch[0]
        for t, p in O.q("select t, payload from event where guid=? and run_id=? and type='stand_pack' and t between ? and ? order by t", P.tank(), P.run, S, S + 60000):
            d = json.loads(p); u = [tuple(float(v) for v in k.split(":")[1:3]) for k in d["units"].split(";") if k]
            if d["chain"] != c or len(u) < 3: continue
            m = (st.median(v[0] for v in u), st.median(v[1] for v in u)); b[(t - S) // 5000 * 5].append(sum(math.dist(v, m) <= 8 for v in u) / len(u))
        deaths += [f"{P.members[g]['name']} chain {max((s, k) for s, k in ch if s <= t)[1] if ch[0][0] <= t else 'before'} {(t - max([s for s, k in ch if s <= t], default=S)) / 1000:.0f} s" for g in P.members for t in P.deaths[g]]
    print(spec.rsplit("/", 1)[-1], " ".join(f"{k}s {mean(v):.0%}" for k, v in sorted(b.items()))); print("   deaths:", deaths)
