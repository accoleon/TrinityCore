"""For every MapDifficultyXCondition: map, difficulty, PC, WSE, and the TE ids / WS ids its WSE tree uses."""
import struct, sys, json
from collections import defaultdict
import wowdb2
wses = wowdb2.open_table("WorldStateExpression").by_id
def walk(eid, tes, wss, depth=0):
    r = wses.get(eid)
    if not r or depth > 10: return
    b = bytes.fromhex(r["Expression"]); pos = 0
    def u8():
        nonlocal pos; v = b[pos]; pos += 1; return v
    def i32():
        nonlocal pos; v = struct.unpack_from("<i", b, pos)[0]; pos += 4; return v
    def single():
        t = u8()
        if t == 1: return ("c", i32())
        if t == 2: w = i32(); wss.add(w); return ("w", w)
        if t == 3:
            f = i32(); a = single(); c = single()
            if f == 22 and a[0] == "c": walk(a[1], tes, wss, depth + 1)
            if f == 38 and a[0] == "c": tes.add(a[1])
            return ("f", f)
        return ("?", 0)
    def value():
        single(); op = u8()
        if op: single()
    def relop():
        value(); c = u8()
        if c: value()
    if not b or b[0] == 0: return
    pos = 1; relop()
    while pos < len(b):
        if u8() == 0: break
        relop()
pc = wowdb2.open_table("PlayerCondition").by_id
mdxc = wowdb2.open_table("MapDifficultyXCondition").by_id
md = wowdb2.open_table("MapDifficulty").by_id
mp = wowdb2.open_table("Map").by_id
out = []
for x in mdxc.values():
    p = pc.get(x["PlayerConditionID"]); d = md.get(x["MapDifficultyID"])
    if not p or not d or not p["WorldStateExpressionID"]: continue
    tes, wss = set(), set()
    walk(p["WorldStateExpressionID"], tes, wss)
    m = mp.get(d["MapID"])
    out.append(dict(map=d["MapID"], name=m["MapName"] if m else "?", diff=d["DifficultyID"], mdxc=x.id, pc=p.id, wse=p["WorldStateExpressionID"], tes=sorted(tes), ws=sorted(wss)))
json.dump(out, open("mdxc.json", "w"), indent=0)
alltes = defaultdict(set)
for o in out:
    for t in o["tes"]: alltes[t].add(f'{o["name"]}/{o["diff"]}')
for t in sorted(alltes): print(t, len(alltes[t]), "; ".join(sorted(alltes[t]))[:300])
print(len(alltes), "time events", file=sys.stderr)
