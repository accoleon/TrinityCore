#!/usr/bin/env python3
"""The rows the moved code emits, per type and party, over the last run of a stack's bot event log, with deaths, errors and
the gathers brought to a stand.

usage: rows.py bots-events.sqlite"""
import collections, json, sqlite3, sys, time

c = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
run = c.execute('select max(run_id) from event').fetchone()[0]
rows = [(t, i, b, s, f, ty, json.loads(p or '{}')) for t, i, b, s, f, ty, p in c.execute(
    'select t, instance_id, by, subsystem, feature, type, payload from event where run_id=? order by t', (run,))]
clock = lambda t: time.strftime('%T', time.localtime(t / 1000))

# the party of an instance, from its run's start row
party = {}
for t, i, b, s, f, ty, p in rows:
    if (s, f, ty) == ('Group', 'run', 'enter') and p.get('what') == 'start':
        party[i] = {'Kedrelsor': 'A', 'Hegei': 'B', 'Kedrelsorc': 'C', 'Torvaldeth': 'D', 'Torvaldethe': 'E', '': 'E'}.get(p.get('puller'), p.get('puller'))   # E's start row has no puller: its tank was not inside yet
letters = ['A', 'B', 'C', 'D', 'E']

def key(s, f, ty, p):
    name = '%s.%s.%s' % (s, f, ty)
    if (f, ty) == ('lead', 'drive'):
        return '%s result=%s' % (name, p.get('result'))
    if (s, f, ty) == ('Group', 'run', 'enter'):
        return name + ' what=guide' if p.get('what') == 'guide' else None
    if (s, f, ty) == ('Guide', 'step', 'failed'):
        return '%s reason=%s' % (name, p.get('reason'))
    if (s, f, ty) == ('Guide', 'step', 'tip'):
        return '%s kind=%s' % (name, p.get('kind'))
    if (s, f, ty) == ('Guide', 'step', 'done'):
        return '%s by=%s' % (name, p.get('by', 'run'))
    if (s, f, ty) == ('Group', 'run', 'leave'):
        return '%s result=%s' % (name, p.get('result'))
    if (s, f, ty) == ('Items', 'loot', 'looted'):
        return name + ' from=dungeon' if p.get('from') == 'dungeon' else None
    return name

# every row the moved code writes, so one that did not occur shows as a line of zeroes
WANTED = ['Debug.startup.map_spawn_index', 'Debug.startup.event_summoned', 'Debug.startup.event_summoned_map',
    'Group.run.enter what=guide', 'Group.lead.drive result=guide_seed', 'Group.lead.drive result=guide_staged_start',
    'Guide.step.open', 'Guide.step.point_z', 'Guide.step.anchored', 'Guide.step.done by=run', 'Guide.step.done by=encounter',
    'Guide.step.tip kind=member_tip', 'Guide.step.tip kind=party_chat', 'Guide.step.failed reason=only_false',
    'Guide.step.failed reason=quest_row', 'Guide.step.failed reason=unresolved_object', 'Guide.step.failed reason=outside_instance',
    'Guide.step.failed reason=encounter_not_engageable', 'Guide.step.failed reason=no_progress',
    'Guide.step.failed reason=no_point_target_absent', 'Travel.steer.path_waypoint', 'Travel.steer.path_waypoint_skipped',
    'Group.lead.path_kept', 'Group.lead.drive result=guide_end', 'Group.lead.drive result=guide_return',
    'Group.lead.drive result=advancing', 'Group.lead.drive result=route_row_done', 'Group.lead.drive result=anchor_gave_up',
    'Group.pull.kill', 'Items.loot.looted from=dungeon', 'Group.lead.drive result=finder_complete',
    'Group.lead.drive result=ending', 'Group.run.leave result=ending_over', 'Group.run.leave result=left_run', 'Group.run.end']
count = collections.Counter()
for t, i, b, s, f, ty, p in rows:
    if (s, f) == ('Guide', 'step') and not p.get('group'):
        continue    # a questing bot's own guide rows
    k = key(s, f, ty, p)
    if k in WANTED:
        count[k, party.get(i, '-')] += 1
print('run', run)
print('%-52s %6s %6s %6s %6s %6s %6s' % tuple(['row'] + letters + ['other']))
for k in WANTED:
    other = sum(n for (name, who), n in count.items() if name == k and who not in letters)
    print('%-52s %6d %6d %6d %6d %6d %6d' % tuple([k] + [count[k, l] for l in letters] + [other]))

print('\nfirst pull, gathers brought to the stand, pulls cleared, boss kills, ending, run end:')
first, shown = {}, []
bosses = set()
for t, i, b, s, f, ty, p in rows:
    who = party.get(i, '-')
    if s == 'Group' and f == 'pull' and ty in ('pull', 'route_pull') and who not in first:
        first[who] = t
        shown.append((t, who, 'first pull', p))
    elif s == 'Group' and ((ty == 'chain' and p.get('result') in ('stand', 'gathered')) or (ty == 'pull' and p.get('result') in ('cleared', 'let_go'))):
        shown.append((t, who, '%s %s' % (ty, p.get('result')), p))
    elif (s, f, ty) == ('Guide', 'step', 'done') and p.get('by') == 'encounter':
        shown.append((t, who, 'step done by encounter', p))
        bosses.add((i, p.get('npc_id')))
    elif (s == 'Group' and f == 'lead' and p.get('result') in ('ending', 'guide_end', 'finder_complete')) or \
            (s, f, ty) in (('Group', 'run', 'end'), ('Group', 'run', 'leave')):
        shown.append((t, who, '%s.%s %s' % (f, ty, p.get('result', p.get('ended_by'))), p))
for t, who, label, p in shown:
    print('  %s %s %-28s %s' % (clock(t), who, label, json.dumps(p)[:260]))

print('\nkills of an encounter boss (Group.pull.kill):')
BOSSES = ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk', 'Hogger', 'Lord Overheat', 'Randolph Moloch')
for t, i, b, s, f, ty, p in rows:
    if (s, f, ty) == ('Group', 'pull', 'kill') and p.get('name') in BOSSES:
        print('  %s %s entry=%s name=%s kill_n=%s' % (clock(t), party.get(i, '-'), p.get('entry'), p.get('name'), p.get('kill_n')))

deaths = collections.Counter((party.get(i, '-'), '%s.%s.%s' % (s, f, ty)) for t, i, b, s, f, ty, p in rows if ty in ('wipe', 'death', 'died'))
print('\ndeaths and wipes:', dict(sorted(deaths.items())))
