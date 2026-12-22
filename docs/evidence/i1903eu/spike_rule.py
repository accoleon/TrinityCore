"""spike_rule.py DIR: the capacity test's spike line against recorded gathers and their outcomes. DIR = a copy of ../i1903dt with extract.py's
f_dd, f_df, f_dn, f_de.pkl. Per variant and healing capacity: the share of fights passed among kills without a death, kills with deaths, and
fights that were not a kill or cost 3+ deaths. old = a member needs the spike and 5 s of its other losses in its pool; heal = less what the healing
capacity gives it over those 5 s, and its other losses less its own healing. Both strike the largest creature in `new focus`."""
import os, sys, io, contextlib
os.chdir(sys.argv[1]); sys.path.insert(0, ".")
import model
src = open("proj.py").read()
OLD = "if pool[n]<=OPT['spk']*SPK[e]+SPS*rest: return kill+draw,round(t),'d'"
NEW = "if pool[n]<=max(0,OPT['spk']*SPK[e]+SPS*(rest*(1-selfo)-(cap*need[n]/tot if tot else 0))): return kill+draw,round(t),'d'"
LOW = "low=min(al,key=lambda i:hs[i]); d=dm"
assert OLD in src and LOW in src
VAR = {"old": src, "heal": src.replace(OLD, NEW), "old, new focus": src.replace(LOW, LOW.replace("min", "max")), "heal, new focus": src.replace(OLD, NEW).replace(LOW, LOW.replace("min", "max"))}
for tag, text in VAR.items():
    for m in ("proj", "projection_vs_outcome"):
        sys.modules.pop(m, None)
    import types
    p = types.ModuleType("proj"); exec(compile(text, "proj", "exec"), p.__dict__); sys.modules["proj"] = p
    import projection_vs_outcome as O
    for cap in (153, 180, 204):
        n = {"clean kill": [0, 0], "kill, 1-2 deaths": [0, 0], "lost or 3+ deaths": [0, 0]}
        for (c, j), l in O.R.items():
            for f, t in l:
                d = f["d"]; mem = [x.split(":") for x in d["members"].split()]; oth = [x for x in mem if x[1] != "t"]; inc = [float(x[2][:-1]) + .01 for x in oth]
                sh = {x[0]: i / sum(inc) for x, i in zip(oth, inc)}
                k, s, w = p.project(list(c), d["d1"], d["aoe_exp"], d["lust"], d["proj_draw_s"], d["tank_reach"], d["other_reach"], cap * 1e3, sh, 1.4657e6, 1.4657e6, join=[(model.H, t)] if j else ())
                g = "lost or 3+ deaths" if f["o"]["outcome"] != "kill" or len(f["deaths"]) >= 3 else "clean kill" if not f["deaths"] else "kill, 1-2 deaths"
                n[g][0] += s is None and k is not None; n[g][1] += 1
                if len(c) + j >= 8:
                    h = "8+ creatures " + g; n.setdefault(h, [0, 0]); n[h][0] += s is None and k is not None; n[h][1] += 1
        print(f"{tag:16s} healing {cap}k  " + "   ".join(f"{g}: {a}/{b} passed" for g, (a, b) in n.items()))
