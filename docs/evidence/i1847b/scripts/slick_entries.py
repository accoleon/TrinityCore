"""Per Twin Fangs pull in a bots-events file: Noxious Slick 1309471 applications (Combat/metrics/aura apply) by bot,
the bots struck within 0.5 s of the first (at the forming), the entries after it, and the slick ticks taken."""
import sqlite3, sys, collections
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in [int(x) for x in sys.argv[2].split(",")]:
    o, = con.execute("select opened_ms from encounter where id=?", (eid,)).fetchone()
    guids = [g for g, in con.execute("select guid from encounter_player where encounter=?", (eid,))]
    q = ",".join(map(str, guids))
    apps = con.execute(f"select guid, t, x, y from event where feature='metrics' and type='aura' and guid in ({q}) and t between ? and ? "
                       "and json_extract(payload,'$.spell')=1309471 and json_extract(payload,'$.what')='apply' order by t", (o + 160000, o + 200000)).fetchall()
    ticks = con.execute(f"select count(*) from event where feature='damage' and type='taken' and guid in ({q}) and t between ? and ? "
                        "and json_extract(payload,'$.spell')=1309471", (o + 160000, o + 200000)).fetchone()[0]
    if not apps: print(f"enc {eid}: no slick"); continue
    first = apps[0][1]
    form = {g for g, t, x, y in apps if t <= first + 500}
    later = [(g, t) for g, t, x, y in apps if t > first + 500]
    per = collections.Counter(g for g, _ in later)
    print(f"enc {eid}: forming at {(first - o) / 1000:.1f} s: {len(form)} bots struck; later entries {len(later)} by {len(per)} bots "
          f"(most {per.most_common(1)[0][1] if per else 0}); ticks taken {ticks}; entry times " +
          " ".join(f"{(t - o) / 1000:.0f}" for _, t in later[:40]))
