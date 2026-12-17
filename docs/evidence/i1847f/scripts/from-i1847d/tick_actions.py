import sqlite3, sys, json, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    names = dict(con.execute("select guid,name from encounter_player where encounter=?", (eid,)))
    why = collections.Counter(); amt = collections.Counter()
    for g, t, x, y, p in con.execute("select v.guid,v.t,v.x,v.y,v.payload from event v join encounter_player e on e.guid=v.guid and e.encounter=? where v.type='taken' and v.t between ? and ? and json_extract(v.payload,'$.spell') in (1309471,1308556) and json_extract(v.payload,'$.damage')>0 order by v.t", (eid, o+162500, o+190000)):
        d = json.loads(p)
        last = con.execute("select t, feature, type, payload from event where guid=? and t between ? and ? and feature in ('avoid','encounter','spacing') and not (feature='avoid' and payload like '%clear%') order by t desc limit 1", (g, t-1500, t)).fetchone()
        k = "-"
        if last:
            lp = json.loads(last[3]); k = f"{last[1]}.{last[2]}:{lp.get('what') or lp.get('why') or lp.get('kind')}"
        why[k] += 1; amt[k] += d.get("damage",0)+d.get("absorbed",0)
        if len(sys.argv) > 3: print(f"  {(t-o)/1000:.1f} {names[g]:14} ({x:.0f},{y:.0f}) {d['spell']} {d.get('damage')} last {k}")
    print(eid, "ticks by last action:", ", ".join(f"{k} {v} ({amt[k]//1000}k)" for k, v in why.most_common()))
