"""Pulls of a boss from a bots-events database, in one structure: load(db, run_id, name). Seconds from the encounter's start."""
import sqlite3, json
KINDS = ("Combat.damage", "Combat.heal", "Combat.death", "Group.pull", "Combat.rotation", "Combat.encounter", "Combat.dispel", "Combat.cooldown", "Combat.timeline",
         "Combat.avoid", "Combat.spacing", "Encounter.pull", "Group.controller", "Items.consumable", "Combat.knockback", "Movement.owner")
def load(db, run, name, kinds=KINDS, ids=None):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); out = []
    for i, o, z, res, inst in c.execute("select id,opened_ms,ended_ms,result,instance_id from encounter where run_id=? and name=? order by opened_ms", (run, name)).fetchall():
        if ids and i not in ids: continue
        who = {g: (n, cl, sp) for g, n, cl, sp in c.execute("select guid,name,class,spec from encounter_player where encounter=?", (i,))}
        q = ",".join(map(str, who)); ev = []
        for f, ty, t, g, x, y, p in c.execute(f"select subsystem||'.'||feature,type,t,guid,x,y,payload from event where run_id=? and guid in ({q}) and t between ? and ? order by t,id", (run, o - 5000, z + 4000)):
            if f in kinds: ev.append(((t - o) / 1000, g, f, ty, x, y, json.loads(p)))
        tag = next(iter(who.values()))[0][-2:]
        out.append(dict(id=i, tag=tag, result=res, len=(z - o) / 1000, who=who, ev=ev, inst=inst, o=o,
                        deaths=[(g, t / 1000 if t < 1e9 else (t - o) / 1000, s, k) for g, t, s, k in c.execute("select guid,t_ms,spell,killer_name from encounter_death where encounter=? order by t_ms", (i,))]))
    return out
ROLE = {268: "Brew", 264: "Resto", 103: "Feral", 71: "Arms", 260: "Outlaw"}
def role(p, g): return ROLE.get(p["who"][g][2], str(p["who"][g][2]))
