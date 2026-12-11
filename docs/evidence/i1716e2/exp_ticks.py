"""Expurgation 383346 per tick on Nek'zali: ours (slice telemetry, one encounter) and the reference kill (wcl-ref events)."""
import json, sqlite3, statistics, subprocess, sys
db, enc = sys.argv[1], int(sys.argv[2])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e = con.execute("SELECT opened_ms, ended_ms FROM encounter WHERE id=?", (enc,)).fetchone()
rows = con.execute("""SELECT json_extract(payload,'$.caster'), json_extract(payload,'$.amount'), json_extract(payload,'$.crit')
  FROM event WHERE type='spellhit' AND t BETWEEN ? AND ? AND json_extract(payload,'$.spell')=383346
  AND json_extract(payload,'$.victim') LIKE 'Nek%'""", (o, e)).fetchall()
fight = (e - o) / 1000
def line(label, amts, crits, secs):
    nc = [a for a, c in zip(amts, crits) if not c]
    print(f"  {label:28s} ticks {len(amts):4d}  per tick {statistics.mean(amts):7.0f}  non-crit median {statistics.median(nc) if nc else 0:7.0f}"
          f"  first {amts[0] if amts else 0:6d}  per min {len(amts)/secs*60:5.1f}  total {sum(amts)/1e6:5.2f} M  k/s {sum(amts)/secs/1000:5.2f}")
print(f"ours: encounter {enc}, {fight:.1f} s")
by = {}
for c, a, cr in rows: by.setdefault(c, ([], []))[0].append(a); by[c][1].append(bool(cr))
allours = []
for c in sorted(by):
    line(c, *by[c], fight); allours += by[c][0]
ref = json.loads(subprocess.run(["tools/wcl-ref/wcl-ref", "events", "3470", "--ability", "383346", "--type", "damage", "--limit", "0", "--json", "--offline"],
    capture_output=True, text=True).stdout or "{}")
kills = ref.get("kills") or ref.get("timelines") or []
for k in kills:
    evs = k.get("events") or k.get("timeline") or []
    secs = k.get("duration_s") or k.get("duration") or 192.0
    print(f"reference: {k.get('label', k.get('code',''))} {secs} s")
    rb = {}
    for ev in evs:
        if ev.get("type") != "damage": continue
        rb.setdefault(ev.get("source"), ([], []))[0].append(int(ev.get("amount") or 0)); rb[ev.get("source")][1].append(bool(ev.get("hitType") == 2 or ev.get("crit")))
    allref = []
    for s in sorted(rb, key=str): line(str(s), *rb[s], secs); allref += rb[s][0]
    print(f"pooled per tick: ours {statistics.mean(allours):.0f}, reference {statistics.mean(allref):.0f}, ratio {statistics.mean(allours)/statistics.mean(allref):.2f}")
