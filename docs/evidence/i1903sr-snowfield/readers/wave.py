"""wave.py ROOT ARCHIVE NAME [CUT]: per key of ARCHIVE the valley's seconds; the snow field's seconds of fight and out of combat (from its first blow to
the ridge's), creatures in the fight at most, deaths up to second CUT; the first blow and death of the three Frostfangs of route pull 24 beside the
last death of pulls 17-23; every creature of no pull 17-24 engaged during the snow field's gather; and every capacity decision on chain 1100."""
import collections, importlib.machinery, importlib.util, json, sqlite3, statistics, sys
from pathlib import Path
root, archive, name = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
CUT = int(sys.argv[4]) if len(sys.argv) > 4 else 2100
sys.path[:0] = [str(root / "tools/mplus-run"), str(root / "tools/mplus-compare")]
def load(n, path):
    loader = importlib.machinery.SourceFileLoader(n, str(path))
    mod = importlib.util.module_from_spec(importlib.util.spec_from_loader(n, loader)); sys.modules[n] = mod
    loader.exec_module(mod); return mod
run = load("mplus_run", root / "tools/mplus-run/mplus-run")
places, arc, mpc = run.places, run.arc, run.mpc
layout = places.Layout(root / "tools/mplus-run/dungeons/den-of-nalorakk.toml")
way = layout.route("blood")
FANGS = (12195064, 12195062, 12195063)
db = arc.Archive(archive)
con = sqlite3.connect(f"file:{db.path}?mode=ro", uri=True)
table = []
for key in db.keys(mpc.SPEC_NAMES, layout.mode):
    rows = db.read(key, CUT)
    side = places.Side(layout, rows.damage, rows.taken, rows.end)
    by = {n: (a, b) for n, a, b in places.key_bounds(layout, rows, side)}
    va, vb = by.get("valley", (None, None))
    sa, sb = by.get("snow field", (None, None))
    label = name + key.label
    spawn = {e.creature: e.spawn for e in rows.engaged}
    guid_of = {s: g for g, s in spawn.items()}
    print(f"== {label}: valley {va and round(va)}-{vb and round(vb)}, snow field {sa and round(sa)}-{sb and round(sb)}, read to {rows.end:.0f}")
    died = [(t, key.members[g]["spec"]) for t, g in rows.died if g in key.members and t <= CUT]
    print("   deaths", len(died), " ".join(f"{w}@{t:.0f}" for t, w in died), "| wipes", [round(w) for w in rows.wipes])
    if sa is None:
        continue
    end = sb if sb is not None else rows.end
    fight = sum(side.fight[int(sa) + i] for i in range(int(end - sa)))
    most = max(len(side.alive[min(side.n - 1, i)]) for i in range(int(sa), int(end)))
    gather = [side.killed.get(g) for g, s in spawn.items() if 17 <= way.get(s, 0) <= 23 and side.life.get(g)]
    last = max(t for t in gather if t is not None)
    alive = sum(t is None for t in gather)
    fang = []
    for s in FANGS:
        g = guid_of.get(s)
        life = side.life.get(g) if g else None
        first = life[0][0] if life else None
        dead = side.killed.get(g) if g else None
        fang.append((s, first, dead))
    inside = sum(f is not None and f < last for _, f, _ in fang)
    print(f"   gather's last death +{last - sa:.0f} ({len(gather)} struck, {alive} alive); Frostfangs struck inside {inside}/3: " +
          " ".join(f"{s} +{'-' if f is None else round(f - sa)}..+{'-' if d is None else round(d - sa)}" for s, f, d in fang))
    for e in rows.engaged:
        if sa - 5 <= e.t <= last and not 17 <= way.get(e.spawn, 0) <= 24:
            print(f"   unplanned +{e.t - sa:.0f} {e.name} {e.spawn} entry {e.entry} (route pull {way.get(e.spawn, '-')}) at ({e.x:.0f},{e.y:.0f})")
    table.append((label, None if vb is None else vb - va, None if sb is None else fight, None if sb is None else sb - sa - fight, most, len(died), inside))
    k = con.execute("select run_id,started_ms,instance_id from keystone_run k where exists(select 1 from keystone_member m where m.keystone_run=k.id and m.guid=?)", (next(iter(key.members)),)).fetchall()[-1]
    ids = ",".join(map(str, key.members))
    for t, payload in con.execute(f"select t,payload from event_row where run_id=? and feature='pull' and type='capacity' and guid in ({ids}) order by t", (k[0],)):
        p = json.loads(payload)
        if p.get("result") == "decide" and p.get("chain") == 1100 and (t - k[1]) / 1000 <= CUT:
            print(f"   1100 decide +{(t - k[1]) / 1000:.0f} s: pulls {p.get('pulls_taken')}/{p.get('pulls_total')} chosen {p.get('chosen')}/{p.get('ceiling')} parts {p.get('parts')} reason {p.get('reason')} away {p.get('away')} away_s {p.get('away_s')} " +
                  " ".join(f"{x}={p[x]}" for x in ("spare_why", "spare_s", "proj_kill_s", "whole_kill_s", "proj_draw_s", "d1", "aoe_exp", "lust", "plan") if x in p))
def med(i): v = [r[i] for r in table if r[i] is not None]; return f"{statistics.median(v):.0f}" if v else "-"
print("\nkey      valley  snow fight  out  most  deaths  fangs inside")
for r in table:
    print(f"{r[0]:8} " + " ".join(f"{'-' if x is None else round(x):>6}" for x in r[1:]))
print("median   " + " ".join(f"{med(i):>6}" for i in range(1, 6)), " | valley<=110:", sum(r[1] is not None and r[1] <= 110 for r in table), "| 3 fangs inside:", sum(r[6] == 3 for r in table), "| no death:", sum(r[5] == 0 for r in table), "of", len(table))
