"""Evaluate every MapDifficultyXCondition's PlayerCondition WorldStateExpression under two world-state/time-event settings; print what changes."""
import struct, sys, json, os
from collections import defaultdict
import wowdb2

now = int(sys.argv[1]) if len(sys.argv) > 1 else 0
base_ws = {}
for line in open(os.path.join(os.path.dirname(__file__), "ws_live.tsv")):
    i, v, maps = line.rstrip("\n").split("\t")
    base_ws[int(i)] = (int(v), set(int(x) for x in maps.split(",") if x.strip()))
TE_DATES = json.loads(os.environ.get("TE_DATES", "{}"))      # {"2124": unix, ...}
TE_BASE = json.loads(os.environ.get("TE_BASE", "{}"))
WS_SET = json.loads(os.environ.get("WS_SET", "{}"))          # {"21577": 1}

wses = wowdb2.open_table("WorldStateExpression").by_id
unknown_fn = defaultdict(int)

def ev(eid, mapid, ws_over, te_on, ted, depth=0):
    r = wses.get(eid)
    if not r or depth > 10: return False
    b = bytes.fromhex(r["Expression"]); pos = 0
    def u8():
        nonlocal pos; v = b[pos]; pos += 1; return v
    def i32():
        nonlocal pos; v = struct.unpack_from("<i", b, pos)[0]; pos += 4; return v
    def single():
        t = u8()
        if t == 1: return i32()
        if t == 2:
            w = i32()
            if str(w) in ws_over: return ws_over[str(w)]
            v = base_ws.get(w)
            if not v: return 0
            val, maps = v
            if maps and mapid not in maps: return 0
            return val
        if t == 3:
            f = i32(); a = single(); c = single()
            if f == 22: return 1 if ev(a, mapid, ws_over, te_on, ted, depth + 1) else 0
            if f == 38: return 1 if (te_on and str(a) in ted and now >= ted[str(a)]) else 0
            if f in (15, 7): return 0
            unknown_fn[f] += 1; return 0
        return 0
    def value():
        l = single(); op = u8()
        if op == 0: return l
        r_ = single()
        return {1: l + r_, 2: l - r_, 3: l * r_, 4: (l // r_ if r_ else 0), 5: (l % r_ if r_ else 0)}.get(op, l)
    def relop():
        l = value(); c = u8()
        if c == 0: return l != 0
        r_ = value()
        return {1: l == r_, 2: l != r_, 3: l < r_, 4: l <= r_, 5: l > r_, 6: l >= r_}.get(c, False)
    if not b or b[0] == 0: return False
    pos = 1; res = relop()
    while pos < len(b):
        lg = u8()
        if lg == 0: break
        s = relop()
        res = (res and s) if lg == 1 else (res or s) if lg == 2 else (res != s)
    return res

pc = wowdb2.open_table("PlayerCondition").by_id
mdxc = wowdb2.open_table("MapDifficultyXCondition").by_id
md = wowdb2.open_table("MapDifficulty").by_id
mp = wowdb2.open_table("Map").by_id
changes = []
for x in mdxc.values():
    p = pc.get(x["PlayerConditionID"]); d = md.get(x["MapDifficultyID"])
    if not p or not d or not p["WorldStateExpressionID"]: continue
    mapid = d["MapID"]
    a = ev(p["WorldStateExpressionID"], mapid, WS_SET, True, TE_BASE)
    b_ = ev(p["WorldStateExpressionID"], mapid, WS_SET, True, TE_DATES)
    if a != b_:
        m = mp.get(mapid)
        changes.append((mapid, m["MapName"] if m else "?", d["DifficultyID"], x.id, p.id, "open" if b_ else "CLOSED", p["FailureDescription"]))
for c in sorted(changes): print(*c, sep="\t")
print("changes:", len(changes), "unknown functions:", dict(unknown_fn), file=sys.stderr)
