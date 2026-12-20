#!/usr/bin/env python3
"""Per kill-first creature of a slice's telemetry run: when it engaged the party (pull engaged), when the controller's
target lane ordered each member onto it (Group.controller.order kind target), each ordered member's first damage on it,
every member's damage on it, and when it died (pull kill) - its time to kill from its engage.

usage: effigy_orders.py SQLITE RUN_ID [ENTRY ...]   (default entries: the Den of Nalorakk kill_first lines)"""
import json, sqlite3, statistics, sys
from collections import defaultdict

db, run = sys.argv[1], int(sys.argv[2])
entries = [int(x) for x in sys.argv[3:]] or [245567, 272074, 248666, 246591, 244759]
con = sqlite3.connect("file:%s?mode=ro" % db, uri=True)
rows = con.execute("SELECT t, guid, feature, type, payload FROM event WHERE run_id=? AND ((feature='pull' AND type IN ('engaged','kill')) "
                   "OR (feature='controller' AND type='order') OR (feature='damage' AND type='done')) ORDER BY t", (run,)).fetchall()
bots = dict(con.execute("SELECT guid, name FROM bot").fetchall()) if con.execute(
    "SELECT name FROM sqlite_master WHERE name='bot'").fetchone() else {}
units = {}
order_to = {}
for t, guid, feature, typ, payload in rows:
    p = json.loads(payload or "{}")
    if feature == "pull" and p.get("entry") in entries:
        u = units.setdefault(p["guid"], dict(name=p["name"], entry=p["entry"], orders={}, first={}, dmg=defaultdict(int)))
        if typ == "engaged":
            u.setdefault("engaged", t)
        elif typ == "kill":
            u.setdefault("died", t)
    elif feature == "controller" and p.get("kind") == "target" and p.get("target_entry") in entries:
        order_to[p["order_id"]] = p
        for g, u in units.items():
            if int(g.rsplit("-", 1)[1], 16) == p["target_guid"] and "died" not in u:
                if p["state"] == "issued":
                    u["orders"].setdefault(p["bot"], t)
                if p["state"] == "fired":
                    u["first"].setdefault(p["bot"], t)
    elif feature == "damage" and p.get("target_entry") in entries and p.get("target_guid") in units:
        units[p["target_guid"]]["dmg"][bots.get(guid, guid)] += p.get("amount", 0)

ttk = []
print("unit | engaged (local) | order issued after engage, s (per member) | first damage after engage, s | time to kill, s | damage on it per member")
for g, u in units.items():
    e = u.get("engaged")
    if e is None:
        continue
    d = u.get("died")
    if d is not None:
        ttk.append((d - e) / 1000)
    import datetime
    when = datetime.datetime.fromtimestamp(e / 1000).strftime("%H:%M:%S.%f")[:-3]
    print("%s %s | %s | %s | %s | %s | %s" % (u["name"], g.rsplit("-", 1)[1], when,
          " ".join("%s %.1f" % (b, (t - e) / 1000) for b, t in sorted(u["orders"].items())) or "none",
          " ".join("%s %.1f" % (b, (t - e) / 1000) for b, t in sorted(u["first"].items())) or "none",
          "%.1f" % ((d - e) / 1000) if d else "alive/despawned",
          " ".join("%s %d" % (b, v) for b, v in sorted(u["dmg"].items()))))
if ttk:
    print("pooled: %d killed, time to kill from engage median %.1f s, worst %.1f s (reference: 9.4 s median from the summon, "
          "20 instances in four logged runs +2..+24; docs/evidence/i1903an/effigy.txt)" % (len(ttk), statistics.median(ttk), max(ttk)))
