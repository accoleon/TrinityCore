import sqlite3, json, collections
db = sqlite3.connect("file:/home/accoleon/wowmidnight/stacks/active/slice-i1024/logs/worldserver/bots-events.sqlite?mode=ro", uri=True)
c = collections.Counter()
for l, p in db.execute("select level,payload from event where guid=45 and type in ('cast_refused','cast_unverified')"):
    p = json.loads(p); c[(l, p.get("spell"), p.get("result"), (p.get("why") or "")[:60])] += 1
for k, v in sorted(c.items(), key=str): print(k, v)
