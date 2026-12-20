# Timer-to-Hoardmonger pull per party: keystone 'running' (timer start, minus elapsed_ms) to the first
# Group.pull.pull of The Hoardmonger (241812). Usage: hoard.py <bots-events.sqlite>
import sqlite3, sys, json
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
start = {}
# group names restart at each boot: a party is (run_id, group)
for t, p, rid in db.execute("select t,payload,run_id from event where subsystem='Group' and feature='run' and type='keystone' order by t"):
    d = json.loads(p)
    if d.get('result') == 'running':
        start.setdefault(f"run {rid} {d['group']}", t - d.get('elapsed_ms', 0))
for t, p, rid in db.execute("select t,payload,run_id from event where subsystem='Group' and feature='pull' and type='pull' and payload like '%241812%' order by t"):
    d = json.loads(p)
    g = f"run {rid} {d.get('group')}"
    if g in start:
        print(f"{g}: timer start -> The Hoardmonger pull {(t - start.pop(g)) / 1000:.1f} s")
for g in start:
    print(f"{g}: timer started, no Hoardmonger pull")
