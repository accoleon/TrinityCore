#!/usr/bin/env python3
"""Per bot and per quest of a staged solo wave, with or without the hunt (read-only).

usage: hunt_table.py <bots-events.sqlite> <run_id> [name prefix] [end ms]

A bot's time starts at its `cursor staged` event (quest in the log, placed, told to quest) and ends at
`objectives_done`; a bot that never gets there ends at `end ms` (default: its own last event of the run).
"""
import collections
import json
import sqlite3
import statistics
import sys

QUEST = {'are': 25840, 'dja': 65994, 'dro': 39026, 'har': 86877}
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
run = int(sys.argv[2])
prefix = sys.argv[3] if len(sys.argv) > 3 else 'Hunt'
cut = int(sys.argv[4]) if len(sys.argv) > 4 else None


def quest_of(name):
    return next((q for code, q in QUEST.items() if code in name[4:8]), None)


waves = collections.defaultdict(list)
print('bot | quest | credits | done | seconds | kills/min between credits | kills/min from start | deaths | deaths 3+ | most attackers | lowest health share')
for guid, name in c.execute('select guid,name from bot order by name').fetchall():
    quest = quest_of(name)
    if not name.startswith(prefix) or not quest:
        continue
    rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in c.execute(
        'select t,feature,type,payload from event_row where run_id=? and guid=? order by t,id', (run, guid))]
    staged = [r[0] for r in rows if r[1:3] == ('cursor', 'staged')]
    if not staged:
        continue
    start = staged[-1]
    mine = [r for r in rows if r[0] >= start and (cut is None or r[0] <= cut)]
    done = [r[0] for r in mine if r[1:3] == ('quest', 'objectives_done') and r[3].get('quest') == quest]
    end = done[0] if done else (cut or rows[-1][0])
    inside = [r for r in mine if r[0] <= end]
    credits = [r for r in inside if r[1:3] == ('quest', 'objective') and r[3]['quest'] == quest]
    last = {r[3]['object']: (r[3]['to'], r[3]['required']) for r in credits}
    count = sum(r[3]['to'] - r[3].get('from', r[3]['to'] - 1) for r in credits)
    hits = c.execute('select t,source,hp,max_hp,health_removed from damage_taken where run_id=? and guid=? and t between ? and ? order by t',
                     (run, guid, start, end)).fetchall()
    fought = [(t, s) for t, s, *_ in hits if s is not None]

    def attackers(a, b):
        return len({s for t, s in fought if a <= t <= b})
    most = max((attackers(t - 5000, t) for t, _ in fought), default=0)
    deaths = [r for r in inside if r[1:3] == ('death', 'died')]
    share = [max(0, hp - removed) / top for _, s, hp, top, removed in hits if s is not None and top]
    lowest = 0.0 if deaths else min(share, default=1.0)
    span = (credits[-1][0] - credits[0][0]) / 60000 if len(credits) > 1 else 0
    between = (len(credits) - 1) / span if span else 0.0
    from_start = count / ((end - start) / 60000) if end > start else 0.0
    secs = (end - start) / 1000
    deep = sum(attackers(r[0] - 10000, r[0]) >= 3 for r in deaths)
    print(name, quest, ' '.join(f'{o}:{a}/{b}' for o, (a, b) in last.items()) or '-', 'yes' if done else 'no', round(secs),
          round(between, 2), round(from_start, 2), len(deaths), deep, most, round(lowest, 2), sep=' | ')
    waves[quest].append((between, from_start, len(deaths), most, lowest, secs, bool(done), count, end - start))

print()
print('quest | bots | done | mean kills/min between credits | mean kills/min from start | deaths | most attackers | lowest health share | median lowest health share | median seconds to complete (done bots)')
sums = [0.0, 0.0, 0]
for quest, bots in sorted(waves.items()):
    between = statistics.mean(b[0] for b in bots)
    from_start = statistics.mean(b[1] for b in bots)
    deaths = sum(b[2] for b in bots)
    times = [b[5] for b in bots if b[6]]
    sums = [sums[0] + between, sums[1] + from_start, sums[2] + deaths]
    print(quest, len(bots), sum(b[6] for b in bots), round(between, 2), round(from_start, 2), deaths, max(b[3] for b in bots),
          round(min(b[4] for b in bots), 2), round(statistics.median(b[4] for b in bots), 2),
          round(statistics.median(times)) if times else '-', sep=' | ')
print(f'sum over quests: kills/min between credits {sums[0]:.2f}, from start {sums[1]:.2f}; deaths {sums[2]}')
