"""runback_holds.py DB RUN: per level the wipes whose run-back hold at the entrance (`recovery.wipe_hold_end`) ended at its 90 s bound from the wipe, of the wipes with a hold."""
import sqlite3, sys, json, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot")); H = collections.defaultdict(dict)
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='recovery' and type='wipe_hold_end'", (int(sys.argv[2]),)):
    if g in n:
        d = json.loads(p); s = n[g][-2:]; H[s[0]][s, round((t / 1000 - d['since_wipe_s']) / 5)] = d['since_wipe_s']
for l, x in sorted(H.items()): print({'t': '+20', 'u': '+24'}.get(l, l), len(x), 'wipes with a hold;', sum(v >= 89.9 for v in x.values()), 'held to the 90 s bound; the others', sorted(round(v) for v in x.values() if v < 89.9))
