"""The wave's archive (argv[1], an unpacked bots-events.sqlite): keys, members, spell names (wowdb2). Every key is read to its end
or to second CUT."""
import json, re, sqlite3, subprocess, sys
sys.dont_write_bytecode = True
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
CUT = 2000
KEYS = {}      # keystone_run id -> [label, run_id, instance_id, started_ms, read_to_ms]
for i, run, inst, start, ended in c.execute("select id,run_id,instance_id,started_ms,ended_ms from keystone_run where run_id=(select max(run_id) from keystone_run) order by instance_id"):
    KEYS[i] = [None, run, inst, start, min(ended or start + CUT * 1000, start + CUT * 1000)]
MEMBERS = {}   # guid -> (key id, name, spec)
for k, g, name, spec in c.execute("select keystone_run,guid,name,spec from keystone_member"):
    if k not in KEYS: continue
    MEMBERS[g] = (k, name, spec)
    KEYS[k][0] = name[-2:]
SPEC = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety", 104: "Guardian", 264: "Restoration", 62: "Arcane"}
_names = {}
def spell(i):
    if not i: return "melee"
    if i not in _names:
        out = subprocess.run(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2", "get", "SpellName", "--id", str(i)], capture_output=True, text=True).stdout
        m = re.search(r"^Name\s+(.+)$", out, re.M)
        _names[i] = m.group(1).strip() if m else str(i)
    return f"{_names[i]} {i}"
def guids(k, spec=None):
    return [g for g, m in MEMBERS.items() if m[0] == k and (spec is None or m[2] == spec)]
def rows(k, feature, kind, lo=None, hi=None, guid=None):
    _, run, inst, start, end = KEYS[k]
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
    """[begin, end] of the runs of times no further apart than gap_ms."""
    out = []
    for t in times:
        if out and t - out[-1][1] <= gap_ms:
            out[-1][1] = t
        else:
            out.append([t, t])
    return out
def blows(k):
    """Times of every blow between the party and a creature, both ways."""
    _, run, inst, start, end = KEYS[k]
    g = ",".join(map(str, guids(k)))
    return sorted(t for t, in c.execute(f"select t from damage_done where run_id=? and t between ? and ? and guid in ({g}) and flags&4=0 union all "
                                          f"select t from damage_taken where run_id=? and t between ? and ? and guid in ({g}) and source is not null", (run, start, end) * 2))
ROUTE = {k: {"u": "log-22980036", "v": "blood", "w": "log-23351536", "x": "log-22980036", "y": "blood", "z": "log-23351536", "r": "log-22980036", "s": "blood", "t": "log-23351536"}[v[0][0]] for k, v in KEYS.items()}
KEYS = dict(sorted(KEYS.items(), key=lambda x: (x[1][0])))
def boss_at(k):
    """The Hoardmonger's first engagement: its encounter row, else its pull.engaged row (an archive that ends in the fight has no encounter row for every key)."""
    _, run, inst, start, end = KEYS[k]
    seen = [c.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and name='The Hoardmonger'", (run, inst)).fetchone()[0]]
    seen += [t for t, _, p in rows(k, "pull", "engaged") if p.get("entry") == 241812]
    return min((t for t in seen if t), default=None)
