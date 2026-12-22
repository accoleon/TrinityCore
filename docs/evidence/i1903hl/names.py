"""names(connection, run): character guid -> name of one run. The recording's `bot` table keeps one name per guid, and a guid freed by a deleted bot is given
again, so a run's names are read from its own heal rows (target and target_guid), and only a guid without one from the table."""
import collections as C
def names(c, run):
    n = C.defaultdict(C.Counter)
    for g, t, k in c.execute("select json_extract(payload,'$.target_guid'),json_extract(payload,'$.target'),count(*) from event where run_id=? and feature='heal' and type='done' group by 1,2", (run,)):
        if g and str(g).startswith("Player"): n[int(g.split("-")[-1], 16)][t] += k
    out = {g: v.most_common(1)[0][0] for g, v in n.items()}
    for g, t in c.execute("select guid,name from bot"): out.setdefault(g, t) if g not in out and t not in out.values() else None
    return out
