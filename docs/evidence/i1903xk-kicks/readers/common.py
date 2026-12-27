"""An unpacked bots-events.sqlite (argv[1]): keys, members, spell names (wowdb2). A key is named by the last two letters of its bots and its route."""
import math, json, os, re, sqlite3, subprocess, sys
sys.dont_write_bytecode = True
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
CUT = 2100
KEYS = {}      # keystone_run id -> [label, run_id, instance_id, started_ms, read_to_ms, route, level]
for i, run, inst, start, ended, route, level in c.execute("select id,run_id,instance_id,started_ms,ended_ms,route,level from keystone_run"):
    if os.environ.get("RUNS") and str(run) not in os.environ["RUNS"].split(","): continue   # server runs of the archive to read
    KEYS[i] = [None, run, inst, start, min(ended or start + CUT * 1000, start + CUT * 1000), route, level]
MEMBERS = {}   # guid -> (key id, name, spec, role)
for k, g, name, spec, role in c.execute("select keystone_run,guid,name,spec,role from keystone_member"):
    if k not in KEYS: continue
    MEMBERS[g] = (k, name, spec, role)
    KEYS[k][0] = name[-2:]

if os.environ.get("WINDOW"):   # read each play of this set to its end: Sentinel of Winter's death (parties o, p), the last death of the pack's Grizzled Warbringers' mounts (parties q, x, y)
    for i, v in KEYS.items():
        entry, name = (245146 if v[0][0] in "qxy" else 244100), "killed"
        r = c.execute("select max(b.end_ms),min(b.end_by=?) from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.entry=? and b.begin_ms>=?", (name, v[1], v[2], entry, v[3])).fetchone()
        if r[0] and r[1]: v[4] = r[0]
KEYS = dict(sorted(KEYS.items(), key=lambda x: (x[1][5], x[1][0])))
SPEC = {62: "Arcane", 65: "HolyPal", 71: "Arms", 104: "Guardian", 250: "Blood", 261: "Subtlety", 262: "Elemental", 264: "RestoSh", 266: "Demo", 268: "Brew", 257: "HolyPriest"}
_names = {}
def spell(i):
    if not i: return "melee"
    if i not in _names:
        out = subprocess.run(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2", "get", "SpellName", "--id", str(i)], capture_output=True, text=True).stdout
        m = re.search(r"^Name\s+(.+)$", out, re.M)
        _names[i] = m.group(1).strip() if m else str(i)
    return f"{_names[i]} {i}"
def guids(k, role=None):
    return [g for g, m in MEMBERS.items() if m[0] == k and (role is None or m[3] == role)]
def who(g):
    m = MEMBERS.get(g)
    return SPEC.get(m[2], m[2]) if m else g
def rows(k, feature, kind, lo=None, hi=None, guid=None):
    run, start, end = KEYS[k][1], KEYS[k][3], KEYS[k][4]
    sql = "select t,guid,payload from event_row where run_id=? and feature=? and type=? and t between ? and ?"
    args = [run, feature, kind, start if lo is None else lo, end if hi is None else hi]
    if guid is not None:
        sql += " and guid=?"; args.append(guid)
    else:
        sql += f" and guid in ({','.join(str(g) for g in guids(k))})"
    return [(t, g, json.loads(p)) for t, g, p in c.execute(sql + " order by t", args)]
def sec(k, t):
    return (t - KEYS[k][3]) / 1000
def spans(times, gap_ms):
    out = []
    for t in times:
        if out and t - out[-1][1] <= gap_ms: out[-1][1] = t
        else: out.append([t, t])
    return out
def blows(k):
    run, start, end = KEYS[k][1], KEYS[k][3], KEYS[k][4]
    g = ",".join(map(str, guids(k)))
    return sorted(t for t, in c.execute(f"select t from damage_done where run_id=? and t between ? and ? and guid in ({g}) and flags&4=0 union all "
                                          f"select t from damage_taken where run_id=? and t between ? and ? and guid in ({g}) and source is not null", (run, start, end) * 2))
