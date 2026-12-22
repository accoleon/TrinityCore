"""own.py: the members' own healing (healer's included) by creatures alive: k a second effective and with overhealing, the loss it answers, the party's damage in the
same seconds, before the first death. Then its largest sources, effective + overhealing, ours against the reference (seconds with 7 and more alive)."""
import collections, pickle
import ours_need as O, pack_lib as L
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
tk, hl, role, al = O.reference(); rs = L.ref("26582959")
G = [dict(taken=tk, heals=hl, role=role, deaths=[], o={"fight_s": 199}, key=("ref",))] + F
C = collections.defaultdict(collections.Counter); SRC = collections.defaultdict(collections.Counter)
for f in G:
    who = "ref" if f["key"][0] == "ref" else "ours"; n = int(f["o"]["fight_s"]) + 1
    a = al if who == "ref" else O.alive(f["life"], n); end = int(min([d[1] for d in f["deaths"]] or [n])); bk = lambda s: "15+" if a[s] >= 15 else "11-14" if a[s] >= 11 else "7-10" if a[s] >= 7 else "4-6" if a[s] >= 4 else "1-3"
    for s in range(min(end, len(a))):
        if a[s]: C[who, bk(s)]["s"] += 1
    for t in f["taken"]:
        s = int(t[0])
        if s < min(end, len(a)) and a[s]: C[who, bk(s)]["loss " + ("tank" if f["role"][t[1]] == "t" else "others")] += t[4]
    for h in f["heals"]:
        s = int(h[0])
        if 0 <= s < min(end, len(a)) and a[s] and h[1] == h[2]:
            k = "tank" if f["role"][h[1]] == "t" else "others"; C[who, bk(s)]["own " + k] += h[4]; C[who, bk(s)]["over " + k] += h[5]
            if a[s] >= 7: SRC[who, f["role"][h[1]]][h[3]] += h[4] + h[5]; SRC[who, f["role"][h[1]]]["eff", h[3]] += h[4]
    if who == "ours":
        pass
import statistics
sp = L.mpc.Spells(); act, ab = L.mpc.resolve_ref("26582959", L.mpc.WclCache(L.RT / "cache" / "warcraftlogs")).master()
print("who, alive: seconds; tank loss, own, own + overhealing; others loss, own, own + overhealing (k a second)")
for k, c in sorted(C.items()):
    x = lambda z: c[z] / c["s"] / 1e3
    print(f"{k[0]:5s} {k[1]:6s} {c['s']:6d}; {x('loss tank'):4.0f} {x('own tank'):4.0f} {x('own tank') + x('over tank'):4.0f} ; {x('loss others'):4.0f} {x('own others'):4.0f} {x('own others') + x('over others'):4.0f}")
for r in "tdh":
    s7 = {w: sum(c["s"] for k, c in C.items() if k[0] == w and k[1] in ("7-10", "11-14", "15+")) for w in ("ref", "ours")}
    keys = {x for w in ("ref", "ours") for x in SRC[w, r] if not isinstance(x, tuple)}
    print({"t": "tank", "d": "three damage dealers", "h": "healer on itself"}[r], "own + overhealing (effective), k a second at 7+, reference / ours")
    for x in sorted(keys, key=lambda x: -max(SRC["ref", r][x] / s7["ref"], SRC["ours", r][x] / s7["ours"]))[:12]:
        print(f"   {ab.get(x) or sp.name(x)} {x}: " + " / ".join(f"{SRC[w, r][x] / s7[w] / 1e3:.1f} ({SRC[w, r]['eff', x] / s7[w] / 1e3:.1f})" for w in ("ref", "ours")))
