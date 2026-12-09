"""Raid damage of one The Coiled Altar pull per stage and target, from an event store and the pull's stage lines:
stage-damage.py <bots-events.sqlite> <encounter id> <Server.log>. Stage bounds are the Zul'jan stage lines of the
pull's [3429 t=...] clock; the last stage ends at the encounter's close. Forwarded Soulbound damage is not a
Combat.damage.done row, so a stage's damage is the damage the players dealt."""
import collections, json, re, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); enc = int(sys.argv[2])
o, e, name = db.execute("select opened_ms, ended_ms, name from encounter where id=?", (enc,)).fetchone()
# the n-th pull's stage lines: the log holds every pull of the boot in order
pulls, cur = [], None
for line in open(sys.argv[3], errors="replace"):
    m = re.search(r"\[3429 t=([\d.]+)s\] Zul'jan \(257911\) stage (.+?) -> (.+)$", line)
    if not m:
        continue
    if m.group(2) == "pull":
        cur = []; pulls.append(cur)
    cur.append((float(m.group(1)), m.group(3).strip()))
nth = [r[0] for r in db.execute("select id from encounter where name=? order by id", (name,))].index(enc)
stages = pulls[nth]
bounds = [(st, t, stages[i + 1][0] if i + 1 < len(stages) else (e - o) / 1000) for i, (t, st) in enumerate(stages)]
dmg = collections.defaultdict(collections.Counter)
for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='damage' and type='done' and t between ? and ?", (o, e)):
    d = json.loads(p); s = (t - o) / 1000
    for st, a, b in bounds:
        if a <= s < b or (st == bounds[-1][0] and s >= a):
            dmg[st][d.get("target_entry")] += d.get("amount", 0); break
tot = 0
print(f"encounter {enc} {name} {(e - o) / 1000:.1f} s")
print("stage|start s|length s|Zul'jan M|Malacrass M|other M|raid M/s")
for st, a, b in bounds:
    c = dmg[st]; z, m = c[257911] / 1e6, c[259854] / 1e6; oth = (sum(c.values()) / 1e6) - z - m; tot += sum(c.values())
    print(f"{st}|{a:.1f}|{b - a:.1f}|{z:.1f}|{m:.1f}|{oth:.2f}|{sum(c.values()) / 1e6 / max(b - a, 0.1):.2f}")
print(f"total {tot / 1e6:.1f} M")
