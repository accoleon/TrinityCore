# A bot teleported onto the raised ground west of the Soulcoil Well: its target picks, arc stand rows and moves, stand
# picks and walk ends for 30 s from the teleport, with the time from the teleport and its position (z 522.1 is the floor).
# usage: python3 -I staged_ledge.py <bots-events.sqlite> <bot name> <teleport epoch ms>
import sqlite3, json, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); name = sys.argv[2]; t0 = int(sys.argv[3])
rows = db.execute("""select e.t, e.x, e.y, e.z, e.feature, e.type, e.payload from event e join bot b on b.guid=e.guid
    where b.name=? and e.t between ? and ? order by e.t""", (name, t0 - 1000, t0 + 30000))
for t, x, y, z, feature, typ, p in rows:
    p = json.loads(p); what = p.get('what')
    if feature == 'target' and typ in ('spread', 'stand_given_back', 'sight_blocked'):
        detail = f"{typ} {p.get('how', p.get('reason', ''))} {p.get('target', p.get('unit', ''))}"
    elif feature == 'encounter' and typ == 'stand':
        detail = f"arc stand {p['kind']} target {p['target']} spot_yd {round(p['spot_yd'], 1)}"
    elif feature == 'encounter' and typ == 'move':
        detail = f"arc move {p['why']} path_type {p.get('path_type')} dest_yd {round(p['dest_yd'], 1)} spline_ms {p.get('spline_ms')}"
    elif feature == 'spacing' and what in ('dps_spot', 'dps_spot_none'):
        detail = f"{what} from {p['from'] or '-'} reason {p['reason']} victim {p['victim']} pathed {p['pathed']} island_rejected {p['island_rejected']} to {round(p['x'], 1)} {round(p['y'], 1)} {round(p['z'], 1)}"
    elif feature == 'spacing' and what == 'stand_walk_end':
        detail = f"stand_walk_end left_yd {round(p['left_yd'], 1)} walked_ms {p['walked_ms']}"
    else:
        continue
    print(f"{round((t - t0) / 1000, 1):6} s  at {round(x, 1)} {round(y, 1)} {round(z, 1)}  {detail}")
