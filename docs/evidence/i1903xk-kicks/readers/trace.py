"""trace.py ARCHIVE PARTY RUN FROM TO: the kick rows of a play between two seconds of its key, with each member's distance to every living Mystic at each cast's begin."""
from common import *
import collections
lab, run, a, b = sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5]); NAMES = dict(c.execute("select guid,name from bot"))
k = next(i for i, v in KEYS.items() if v[0] == lab and v[1] == run); _, run, inst, s, e, route, _ = KEYS[k]; G = guids(k)
KINDS = "enemy_cast enemy_cast_begin enemy_cast_end interrupt_outcome stop_order stop_cast stop_dropped kick_unassigned kick_refused kick_blocked order kick_step_in kick_ledger kick_coming".split()
last = {}
def at(t):
    m = {}
    for g in G:
        r = c.execute("select x,y from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1", (g, t - 1500, t + 1500, t)).fetchone()
        if r: m[g] = r
    o = {}
    for low, ent, x, y in c.execute("select u.low,u.entry,x,y from creature_sample s join unit u on u.id=s.unit where s.instance_id=? and s.run_id=? and s.t between ? and ? and u.entry=245139 order by s.t", (inst, run, t - 1500, t + 1000)): o[low] = (x, y)
    return " | ".join(f"{low}: " + " ".join(f"{who(g)}{math.dist(p, m[g]) / SC:.0f}" for g in G if g in m) for low, p in sorted(o.items()))
v = c.execute("select max(abs(x)) from member_sample where run_id=?", (run,)).fetchone()[0]; SC = 100 if v > 20000 else 10 if v > 8000 else 1
for t, g, ty, p in c.execute(f"select t,guid,type,payload from event_row where run_id=? and t between ? and ? and type in ({','.join('?' * len(KINDS))}) order by t,id", (run, s + a * 1000, s + b * 1000, *KINDS)):
    q = json.loads(p); i = q.get("instance_id")
    if (i is not None and i != inst) or (i is None and g not in G): continue
    if ty == "order" and q.get("kind") != "kick": continue
    if ty == "enemy_cast_begin": print(f"{(t - s) / 1000:.2f}   -- yards {at(t)}")
    keep = {x: (round(y, 2) if isinstance(y, float) else y) for x, y in q.items() if x in ("bot", "caster_entry", "victim_entry", "caster_guid", "victim_guid", "spell", "state", "reason", "why", "result", "kick_spell", "left_ms", "due_in_ms", "end_in_ms", "cost", "casts", "covers", "step_in", "distance", "cast_ms", "attempt", "danger", "text")}
    if ty == "order": keep = f"{keep['bot'][:4]} #{q['order_id']} {keep['state']} {keep['reason']} {keep['spell']} at {q['caster_guid']} cost {keep['cost']} due {keep.get('due_in_ms')} end {keep.get('end_in_ms')} {'step' if keep['step_in'] else ''} {'predicted' if not q['cast_id'] else ''}"
    print(f"{(t - s) / 1000:.2f} {ty} {NAMES.get(g, '')[:4]} {keep}")
