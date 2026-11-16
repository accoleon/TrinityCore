#!/usr/bin/env python3
"""b1_count.py DB [SINCE_T]: per enemy cast instance (cast_id, caster guid): kick_assign count, kick count, and whether the
assigned bot is the one that kicked. SINCE_T defaults to the last Debug.startup.timeline event (the current boot)."""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
since = int(sys.argv[2]) if len(sys.argv) > 2 else c.execute("select max(t) from event where feature='startup' and type='timeline'").fetchone()[0]
names = {g: n for g, n in c.execute("select guid, name from (select guid, json_extract(payload,'$.name') name from event where 0)")} if False else {}
assign = collections.defaultdict(list); kick = collections.defaultdict(list); result = {}
for t, guid, f, ty, p in c.execute("select t,guid,feature,type,payload from event where t>=? and ((feature='timeline' and type='kick_assign') or (feature='rotation' and type='interrupt'))", (since,)):
    j = json.loads(p)
    if f == 'timeline':
        assign[(j['cast_id'], j['caster_guid'])].append(j['assigned'])
    elif j.get('what') == 'kick':
        kick[(j['cast_id'], j['victim_guid'])].append((guid, j.get('assigned')))
    elif j.get('what') == 'kick_result':
        result[(j['cast_id'], j['victim_guid'])] = j['result']
guid2name = dict(c.execute("select guid, json_extract(payload,'$.caster') from event where 0"))
print("kick_assign events: %d over %d cast instances; max per cast %d" % (sum(map(len, assign.values())), len(assign), max([len(v) for v in assign.values()] or [0])))
print("kick events: %d over %d cast instances; max per cast %d" % (sum(map(len, kick.values())), len(kick), max([len(v) for v in kick.values()] or [0])))
print("casts with an assignment AND a kick: %d; kicked by a bot that was not assigned: %d" % (
    sum(1 for k in kick if k in assign), sum(1 for k, v in kick.items() if k in assign for (g, a) in v if not a)))
for k, v in kick.items():
    print("cast %s caster %s: assigned %s, kicks %s, result %s" % (k[0], k[1], assign.get(k), v, result.get(k)))
