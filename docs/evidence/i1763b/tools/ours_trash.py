"""Per creature and ability, the damage bots took from trash in a telemetry file: hits, casts (a source's hits of one
spell within 1.5 s are one cast), damage per cast and hit (`original`: before absorbs), the creature's fight time
(first to last damage event it dealt or took) and damage per second per creature. Args: sqlite [until-local-time]."""
import sys, json, sqlite3, collections, datetime, zoneinfo
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True)
until = None
if len(sys.argv) > 2:
    until = int(datetime.datetime.fromisoformat(sys.argv[2]).replace(tzinfo=zoneinfo.ZoneInfo("America/Los_Angeles")).timestamp() * 1000)
since = None
if len(sys.argv) > 3:
    since = int(datetime.datetime.fromisoformat(sys.argv[3]).replace(tzinfo=zoneinfo.ZoneInfo("America/Los_Angeles")).timestamp() * 1000)
TRASH = {261477, 261490, 263039, 261479, 261480, 261484, 261486, 261487, 261488, 261489, 261491, 261492, 261502, 261503,
         268376, 268485, 269071, 263594, 266447, 266538, 261889, 261890, 261892, 261893, 261894}
names = {}
hits = collections.defaultdict(list)  # (entry, spell) -> [(t, guid, original, target)]
first, last = {}, {}
def seen(guid, t):
    first[guid] = min(first.get(guid, t), t); last[guid] = max(last.get(guid, 0), t)
q = "SELECT t, guid, type, payload FROM event WHERE subsystem='Combat' AND feature='damage' AND type IN ('taken','done')"
for t, bot, typ, payload in db.execute(q):
    if until and t >= until: continue
    if since and t < since: continue
    p = json.loads(payload)
    if typ == "taken":
        e = p.get("source_entry")
        if e not in TRASH: continue
        names[e] = p.get("source"); g = p.get("source_guid")
        if p.get("outcome") in ("parry", "dodge", "miss"): orig = 0
        else: orig = (p.get("original") or 0) + (p.get("blocked") or 0)
        hits[(e, p.get("spell", 0))].append((t, g, orig, bot, p.get("kind")))
        seen(g, t)
    else:
        e = p.get("target_entry")
        if e not in TRASH: continue
        seen(p.get("target_guid"), t)
life = collections.defaultdict(lambda: [0, 0.0])
for g, t0 in first.items():
    e = int(g.split("-")[5]); life[e][0] += 1; life[e][1] += (last[g] - t0) / 1000.0
rows = []
for (e, spell), hs in sorted(hits.items()):
    hs.sort()
    casts = 0; lastcast = {}
    for t, g, o, b, k in hs:
        if k == "periodic": continue
        if g not in lastcast or t - lastcast[g] > 1500:
            casts += 1; lastcast[g] = t
    amount = sum(h[2] for h in hs); n, secs = life[e]
    rows.append(dict(creature=names[e], entry=e, ability=spell, amount=amount, hits=len(hs), casts=casts if spell else 0,
        per_cast=round(amount / casts) if spell and casts else None, per_hit=round(amount / len(hs)), units=n, unit_s=round(secs, 1),
        dps_per_unit=round(amount / secs) if secs else None, cast_every_s=round(secs / casts, 1) if spell and casts else None,
        targets_per_cast=round(len(hs) / casts, 2) if spell and casts else None,
        periodic=sum(1 for h in hs if h[4] == "periodic")))
json.dump(rows, sys.stdout, indent=1)
