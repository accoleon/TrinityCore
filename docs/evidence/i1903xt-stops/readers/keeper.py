"""keeper.py ARCHIVE [LETTERS]: per Arc Lightning 1297778 of a Stormbound Mystic 245139 that was interrupted, stopped or completed: the seconds its interrupter's own interrupt was still away as the cast began, the second it ended, and which stops
stood ready (never pressed, or pressed longer ago than the shortest pause between two presses of it by the same class in the archive). Per play the presses of each stop: what one spent on a cast would have been missed for."""
from common import *
import collections, statistics
STOPS = {192058: ("Capacitor Totem", 60), 107570: ("Storm Bolt", 30), 46968: ("Shockwave", 40), 853: ("Hammer of Justice", 45), 221562: ("Asphyxiate", 45), 2094: ("Blind", 120), 408: ("Kidney Shot", 30), 49576: ("Death Grip", 25), 5246: ("Intimidating Shout", 90)}
KICK = {1766: 15, 6552: 15, 57994: 12, 47528: 15}
let = sys.argv[2] if len(sys.argv) > 2 else None; rowsout = []; press = collections.Counter(); plays = 0
for k, (l, run, inst, s, e, route, lvl) in KEYS.items():
    if let and l[0] not in let: continue
    ev = [(t, ty, g, json.loads(p)) for t, ty, g, p in c.execute("select t,type,guid,payload from event_row where run_id=? and t between ? and ? and type in ('enemy_cast_begin','enemy_cast_end','enemy_cast','interrupt_outcome','stop_order','stop_cast') order by t,id", (run, s, e))]
    mine = set(guids(k)); beg = [(t, p) for t, ty, g, p in ev if ty == 'enemy_cast_begin' and p['instance_id'] == inst and p['caster_entry'] == 245139 and p['spell'] == 1297778]
    if not beg: continue
    plays += 1; used = collections.defaultdict(list)
    for t, ty, g, p in ev:
        if g in mine and ty == 'interrupt_outcome' and p.get('kick_spell') in KICK: used[g, p['kick_spell']].append(t)
        if g in mine and ty == 'stop_cast': used[g, p['spell']].append(t); press[STOPS.get(p['spell'], (p['spell'],))[0]] += 1
    for t, p in beg:
        key = (p['cast_id'], p['caster_guid']); cut = next(((x, g, q) for x, ty, g, q in ev if ty == 'interrupt_outcome' and (q['cast'], q['victim_guid']) == key and q['result'] == 'interrupted'), None)
        done = any(ty == 'enemy_cast' and (q['cast_id'], q['caster_guid']) == key for _, ty, _, q in ev); end = next((x for x, ty, _, q in ev if ty == 'enemy_cast_end' and (q['cast_id'], q['caster_guid']) == key), None)
        away = None
        if cut:
            prev = [x for x in used[cut[1], cut[2]['kick_spell']] if x < t]; away = max(0, (prev[-1] + KICK[cut[2]['kick_spell']] * 1000 - t) / 1000) if prev else 0
        how = 'interrupted' if cut else 'completed' if done else 'ended'
        so = [(round((x - t) / 1000, 2), q['spell'], q.get('bot')) for x, ty, _, q in ev if ty == 'stop_order' and t <= x <= t + p['cast_ms'] and q.get('instance_id') == inst and '245139:1297778' in q['casts']]
        rowsout.append((l, how, away, ((cut[0] if cut else end or t + p['cast_ms']) - t) / 1000, so))
print('plays', plays, 'presses of stops', dict(press)); n = collections.Counter(r[1] for r in rowsout); print(dict(n))
late = [r for r in rowsout if r[2]]; print('interrupts not back as the cast began', len(late), 'of', sum(1 for r in rowsout if r[1] == 'interrupted'), 'seconds away', sorted(round(r[2], 1) for r in late))
print('second of the interrupt: ', [round(statistics.quantiles([r[3] for r in rowsout if r[1] == 'interrupted'], n=10)[i], 2) for i in (0, 4, 8)])
for r in rowsout:
    if r[1] != 'interrupted' or r[4] or (r[2] or 0) > 1: print('  ', r)
