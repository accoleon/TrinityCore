"""Every enemy cast with a cast bar in our archives: outcome, who stopped it, how late, what it dealt, and the kick lane's records
on it (orders with their states, kick_unassigned's reasons, stop orders). Usage: ours_casts.py OUT ARCHIVE:RUN,RUN ..."""
import json, sqlite3, sys
from collections import defaultdict
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import zstcache
from pathlib import Path
RT = Path('/home/accoleon/wowmidnight-runtime')
STOP_AURAS = {119381, 115078, 99, 5211, 5246, 107570, 132169, 118905, 192058, 408, 2094, 22570, 203123, 46968, 132168}
out = []
for spec in sys.argv[2:]:
    arch, runs = spec.split(':')
    db = sqlite3.connect(f"file:{zstcache.materialize(RT/'evidence'/arch/'bots-events-final.sqlite.zst', RT)}?mode=ro&immutable=1", uri=True)
    names = dict(db.execute('select guid,name from bot'))
    for run in map(int, runs.split(',')):
        J = lambda q: [(t, g, ty, json.loads(p)) for t, g, ty, p in db.execute(
            f"select t,guid,type,payload from event where run_id={run} and ({q}) order by t,id")]
        # keystone parties: instance -> level, start
        inst = {}
        for t, g, ty, d in J("subsystem='Group' and feature='run' and type='keystone'"):
            if d.get('result') == 'running':
                inst.setdefault(d.get('instance_id'), (t, d.get('level'), d.get('group')))
        guid_inst = {}
        for t, g, ty, d in J("subsystem='Group' and feature='run' and type='enter'"):
            if g is not None:
                for i, (_, _, grp) in inst.items():
                    if grp == d.get('group'):
                        guid_inst[g] = i
        begun = defaultdict(list); byid = {}
        for t, g, ty, d in J("feature='timeline' and type in ('enemy_cast_begin','enemy_cast')"):
            i = d.get('instance_id')
            if i not in inst or t < inst[i][0]:
                continue
            k = (i, d['caster_guid'])
            if ty == 'enemy_cast_begin':
                o = dict(arch=arch, run=run, inst=i, t=t, cguid=d['caster_guid'], entry=d['caster_entry'], spell=d['spell'], cast_id=d['cast_id'], ms=d['cast_ms'],
                         victim=d.get('victim'), victim_yd=d.get('victim_yd'), nearest_yd=d.get('nearest_yd'), xy=(d['caster_x'], d['caster_y']), how=None, orders=[], stops=[], why=None)
                begun[k].append(o); byid[(i, d['cast_id'])] = o; out.append(o)
            else:
                for o in reversed(begun[k]):
                    if o['spell'] == d['spell'] and o['how'] is None and t - o['t'] <= o['ms'] + 1500:
                        o['how'] = 'completed'; o['end'] = t; break
        kills = {}
        hitsec = defaultdict(set)
        for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and subsystem='Combat' and feature='damage' and type='done'"):
            i = guid_inst.get(g)
            if i is None: continue
            d = json.loads(p)
            tg = d.get('target_guid', '')
            hitsec[(i, t // 1000)].add(tg)
            if d.get('killed'):
                kills[(i, int(tg.rsplit('-', 1)[1], 16))] = t
        for t, g, ty, d in J("feature='rotation' and type='interrupt_outcome'"):
            i = guid_inst.get(g); o = byid.get((i, d.get('cast')))
            if o and d['result'] == 'interrupted' and o['how'] is None:
                o.update(how='interrupted', end=t, by=names.get(g), with_=d['kick_spell'])
        for t, g, ty, d in J("feature='controller' and type='order'"):
            if d.get('kind') != 'kick': continue
            bot = [q for q, n in names.items() if n == d['bot']]
            i = guid_inst.get(bot[0]) if bot else None
            o = byid.get((i, d['cast_id'])) if d['cast_id'] else None
            if o: o['orders'].append((t - o['t'], d['bot'], d['state'], d['reason'], d['order_id'], d['attempt'], d['rank']))
            elif i is not None:
                for o in reversed(begun[(i, d['caster_guid'])]):
                    if o['spell'] == d['spell'] and 0 <= t - o['t'] <= o['ms']: o['orders'].append((t - o['t'], d['bot'], d['state'], d['reason'], d['order_id'], d['attempt'], d['rank'])); break
        for t, g, ty, d in J("feature='controller' and type in ('kick_unassigned','kick_open_need')"):
            o = byid.get((d['instance_id'], d['cast_id']))
            if o and ty == 'kick_unassigned': o['why'] = (t - o['t'], d['danger'], d['why'])
            elif o: o['open_need'] = t - o['t']
        for t, g, ty, d in J("feature='controller' and type='stop_order'"):
            for c in d['casts'].split(','):
                e, s = map(int, c.split(':'))
                for k, v in begun.items():
                    if k[0] == d['instance_id']:
                        for o in v:
                            if o['entry'] == e and o['spell'] == s and 0 <= t - o['t'] <= o['ms'] and not any(x[0] == t - o['t'] for x in o['stops']):
                                o['stops'].append((t - o['t'], d['bot'], d['spell'], d['covers'])); break
        sc = defaultdict(list)
        for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and feature='rotation' and type in ('stop_cast','cast')"):
            d = json.loads(p); s = d.get('spell')
            if s in STOP_AURAS and g in guid_inst: sc[guid_inst[g]].append((t, names.get(g), s))
        dmg = defaultdict(list)
        for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and subsystem='Combat' and feature='damage' and type='taken' and payload not like '%\"melee\"%'"):
            d = json.loads(p)
            i = guid_inst.get(g); sg = d.get('source_guid') or ''
            if i is not None and sg.startswith('Creature'): dmg[(i, int(sg.rsplit('-', 1)[1], 16))].append((t, d['spell'], d['original'], d['damage'] + (d.get('absorbed') or 0), names.get(g)))
        dead = {}
        for (i, c), t in kills.items(): dead[(i, c)] = t
        heal = defaultdict(list)
        for t, g, ty, d in J("feature='timeline' and type='enemy_heal'"): heal[(d['instance_id'], d['caster_guid'], d['spell'])].append((t, d['gain']))
        for k, v in begun.items():
            for o in v:
                o['lvl'] = inst[k[0]][1]; o['since'] = (o['t'] - inst[k[0]][0]) / 1000
                s = o['t'] // 1000
                o['targets'] = len(hitsec[(k[0], s - 1)] | hitsec[(k[0], s)] | hitsec[(k[0], s + 1)])
                if o['how'] is None:
                    kt = dead.get(k)
                    cc = [x for x in sc[k[0]] if o['t'] - 600 <= x[0] <= o['t'] + o['ms'] + 200]
                    if kt and o['t'] - 50 <= kt <= o['t'] + o['ms'] + 100: o.update(how='died', end=kt)
                    elif cc: o.update(how='cc', end=cc[-1][0], by=cc[-1][1], with_=cc[-1][2])
                    else: o['how'] = 'stopped'
                if o['how'] == 'completed':
                    h = [x for x in dmg[k] if 0 <= x[0] - o['end'] <= 8000]
                    o['hits'] = [(x[0] - o['end'], x[1], x[2], x[3]) for x in h][:40]
                    o['healed'] = sum(x[1] for x in heal[(k[0], k[1], o['spell'])] if 0 <= x[0] - o['end'] <= 8000)
json.dump(out, open(sys.argv[1], 'w'))
print(len(out))
