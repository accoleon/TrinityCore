"""What a melee dealer's guard order on an Earthwhisper Tender (241814) buys: its casts stopped and who stops them. guards.py ours.pkl"""
import pickle, sys, collections as C
K = pickle.load(open(sys.argv[1], 'rb')); A = C.defaultdict(C.Counter); H = C.Counter()
for k in K.values():
    R = k['rows']; o = {}
    for t, g, d in R['controller.order']:
        if d['kind'] == 'target' and d.get('role') == 'guard':
            q = o.setdefault(d['order_id'], [g, d['target_guid'], t, t]); q[3] = t
    for x in o.values(): H[k['members'].get(x[0])] += x[3] - x[2]
    kick = {}
    for t, g, d in R.get('rotation.interrupt_outcome', []):
        if d['victim_entry'] == 241814 and d['result'] == 'interrupted': kick[d['cast']] = g
    f = [(t, d) for t, g, d in R.get('timeline.enemy_cast', []) if d['caster_entry'] == 241814]
    for t, g, d in R['timeline.enemy_cast_begin']:
        if d['caster_entry'] != 241814: continue
        h = [x for x in o.values() if x[1] == d['caster_guid'] and x[2] <= t <= x[3] + 1]
        fin = any(z['caster_guid'] == d['caster_guid'] and 0 < tt - t < 4 and z['spell'] == d['spell'] for tt, z in f)
        y = d.get('nearest_yd'); n = 'guarded' if h else 'not guarded'; n += ', a member within 5 yd' if y is not None and y <= 5 else ', none within 5 yd'
        A[n]['finished' if fin else 'interrupted by its guard' if h and kick.get(d['cast_id']) == h[0][0] else 'interrupted by another' if d['cast_id'] in kick else 'stopped or dead'] += 1
for n, v in sorted(A.items()): z = sum(v.values()); print(n, z, {a: '%.0f%%' % (100 * b / z) for a, b in v.items()})
print('seconds of guard orders by member', {a: round(b) for a, b in H.items()})
