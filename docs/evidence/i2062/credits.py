#!/usr/bin/env python3
"""Per sample bot: first and last quest objective credit, the world interaction before it, mechanic skips and failed steps.
Usage: credits.py <bots-events.sqlite> [recheck]"""
import collections, datetime, json, sqlite3, sys

BOTS = {'Qxaldric': 27851, 'Qxberrin': 27964, 'Qxcedric': 27600, 'Qxdorian': 27529, 'Qxedwin': 25298, 'Qxfalric': 25303,
        'Qxgarrett': 27704, 'Qxhaldor': 25325, 'Qxisen': 26512, 'Qxjoren': 50002, 'Qxkelvan': 30459, 'Qxlorin': 30943,
        'Qxmaelis': 38647, 'Qxnorbert': 42622, 'Qxorsin': 40219, 'Qxperrin': 48008, 'Qxquillan': 48557, 'Qxroderic': 49435,
        'Qxstellan': 48352, 'Qxtorvin': 78543, 'Qxulric': 80213, 'Qxvarian': 80216, 'Qxwendel': 80217, 'Qxxander': 79105,
        'Qxyorick': 79176, 'Qxzeran': 86737, 'Qxanselm': 28826}
if sys.argv[2:] == ['recheck']:
    BOTS = {'Rxaldo': 25325, 'Rxbram': 26512, 'Rxcorin': 78759, 'Rxdunan': 79105, 'Rxelric': 27600, 'Rxfabian': 27551,
            'Rxgalen': 30945, 'Rxhobart': 30943, 'Rxivor': 27964, 'Rxjarvis': 27529, 'Rxkendal': 25298, 'Rxlucan': 86737, 'Rxmarek': 30945, 'Rxnorin': 25298}
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
rows = list(db.execute("select t, name, feature, type, payload from event join bot using(guid) where name like 'Qx%' or name like 'Rx%' order by t, event.id"))
clock = lambda t: datetime.datetime.fromtimestamp(t / 1000, datetime.timezone.utc).strftime('%T')
for name, quest in BOTS.items():
    own = [(t, f, y, json.loads(p)) for t, n, f, y, p in rows if n == name]
    staged = next((t for t, f, y, j in own if y == 'cursor.staged' or (f == 'cursor' and y == 'staged')), None)
    last, seen, out = '', set(), []
    for t, f, y, j in own:
        if f == 'interact' or (f == 'loot' and y == 'looted'):
            last = f"{f}.{y} entry={j.get('entry')} {j.get('result', '')} {j.get('kind', '')}".strip()
        if j.get('quest') != quest:
            continue
        key = (y, j.get('objective'), j.get('reason'))
        sec = (t - staged) // 1000 if staged else '?'
        if y in ('objective', 'mechanic_skip', 'turned_in', 'failed', 'problem', 'accepted', 'objectives_done') and key not in seen:
            seen.add(key)
            extra = {k: j[k] for k in ('objective', 'object', 'creature', 'to', 'required', 'reason') if k in j}
            out.append(f"  {clock(t)} +{sec}s {f}.{y} {json.dumps(extra)}" + (f"  <- {last}" if y == 'objective' else ''))
    print(f'## {name} {quest}')
    print('\n'.join(out) if out else '  no event on this quest')
