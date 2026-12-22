"""kicks.py: Earth Bolt 1241214 (Earthwhisper Tender) and Healing Breeze 1297696 in our gathers by most creatures alive: begun, and landed on a member."""
import collections, json, pickle
import ours_need as O
import pack_lib as L
from extract import SETS
C = collections.defaultdict(collections.Counter)
for k in O.SETS:
    path, runs = SETS[k]; c = L.mpc.Ours(str(L.RT / "evidence" / path)).con
    B = collections.Counter(); r = ",".join(map(str, runs))
    for (p,) in c.execute(f"select payload from event where run_id in ({r}) and subsystem='Combat' and feature='timeline' and type='enemy_cast_begin'"):
        B[json.loads(p).get("spell")] += 1
    I = collections.Counter((json.loads(p).get("spell"), json.loads(p).get("result")) for (p,) in c.execute(f"select payload from event where run_id in ({r}) and subsystem='Combat' and feature='rotation' and type='interrupt_outcome'"))
    for s in (1241214, 1297696): C["all runs", s]["begun"] += B[s]; C["all runs", s].update({x[1]: v for x, v in I.items() if x[0] == s})
for f in (f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))):
    n = max(O.alive(f["life"], int(f["o"]["fight_s"]) + 1)); b = "7+" if n >= 7 else "1-6"
    C[b, "gathers"]["Tender seconds"] += sum(z[1] - z[0] for z in f["life"].values() if z[2] == 241814); C[b, "gathers"]["Earth Bolt landed"] += sum(t[3] == 1241214 and t[4] + t[5] > 0 for t in f["taken"]); C[b, "gathers"]["k lost to it"] += sum(t[4] for t in f["taken"] if t[3] == 1241214) / 1e3
for k, c in C.items(): print(*k, {x: round(v) for x, v in c.items()})
