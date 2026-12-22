"""streams.py ARCHIVE:RUN[,RUN] ... : every keystone party of the archives as condensed rows, WORK/pk/<set>.pkl. Seconds from the key's `running` row.
hp [(s, member, hp, max)]; done [(s, member, creature, entry, amount, killed)]; taken [(s, member, creature, entry, spell, removed with overkill, absorbed, hp after, max, killed, kind)]; heals [(s, by, on, effective, over)];
casts [(s, member, spell, cooldown_ms or 0)] (cooldown.cast, and cast_verified without one); mana [(s, pct)] (pull.leftover healer_mana_pct); pos [(s, member, x, y)]; cap, chain, left, wipes, deaths, revives, pots, lust, stagger, enc, auras (lust, sated)."""
import collections, json, pickle, sqlite3, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
W = Path('/home/accoleon/wowmidnight-runtime/scratch-i1903in'); SP = {'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
SETS = dict(p5=('p5',(2,)), p6=('if',(5,)), ie=('ie',(3,)), ii=('ii',(5,)), im=('im',(2,)), hx=('hx',(6,8)), ib=('ib',(3,4)), hu=('hu',(4,5)), chk=('if',(3,)), w1=('in1',(5,)), w2=('in2',(7,)))
KEEP = {('damage','done'),('damage','white'),('damage','pet_white'),('damage','taken'),('damage','stagger_cleared'),('heal','done'),('cooldown','cast'),('rotation','cast_verified'),('death','died'),('death','revived'),('wipe','wipe'),('consumable','used'),('trinket','used'),
 ('pull','capacity'),('pull','chain'),('pull','leftover'),('pull','stand'),('pull','pull'),('pull','melee_gate'),('controller','lust_schedule'),('timeline','group_cooldown'),('controller','order'),('recovery','call'),('rotation','interrupt'),('metrics','aura'),('dispel','ended')}
def one(a):
    key, db, r = a; c = sqlite3.connect(f'file:{W}/raw/{db}.sqlite?mode=ro', uri=True); n = dict(c.execute('select guid,name from bot')); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (r,)):
        d = json.loads(p)
        if d['result'] == 'running' and g in n: K.setdefault(n[g][-2:], (t, d['level'], d['instance_id']))
    out = []
    for s, (t0, lv, inst) in sorted(K.items()):
        M = {g: SP[x[:4]] for g, x in n.items() if x[-2:] == s and x[:4] in SP}; N = {n[g]: v for g, v in M.items()}; q = ','.join(map(str, M))
        f = dict(key=key, run=r, s=s, lv=lv, N=N, **{k: [] for k in 'hp done taken heals casts mana pos cap chain left wipes deaths revives pots lust gcd stagger orders calls auras stand other'.split()}); last = {}
        for t, g, fe, ty, p, x, y in c.execute(f'select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({q}) and t>=? order by t,id', (r, t0 - 20000)):
            sec = (t - t0) / 1000; m = M[g]
            if x and sec - last.get(m, -9) >= .5: f['pos'].append((sec, m, x, y)); last[m] = sec
            if (fe, ty) not in KEEP: continue
            d = json.loads(p); k = fe + '.' + ty
            if fe == 'heal':
                if d['target'] in N:
                    o = N[d['target']]
                    if d.get('target_max_hp'): f['hp'].append((sec, o, d['target_hp'], d['target_max_hp']))
                    f['heals'].append((sec, m, o, d['effective'], d['overheal'], d['spell']))
            elif k == 'damage.taken':
                f['hp'].append((sec, m, d['hp'], d['max_hp'])); f['taken'].append((sec, m, d.get('source_guid') or '', d['source_entry'], d['spell'], d['health_removed'] + d.get('overkill', 0), d.get('absorbed', 0), d['hp'], d['max_hp'], bool(d.get('killed')), d.get('kind'), d['damage']))
            elif fe == 'damage' and ty == 'stagger_cleared': f['stagger'].append((sec, d['pool_before'], d['pool_after']))
            elif fe == 'damage':
                u = d.get('target_guid') or ''
                if u.startswith(('Creature', 'Vehicle')): f['done'].append((sec, m, u, d['target_entry'], d.get('amount', 0), bool(d.get('killed')), d.get('spell', 0)))
            elif k == 'cooldown.cast': f['casts'].append((sec, m, d['spell'], d['cooldown_ms']))
            elif k == 'rotation.cast_verified': f['casts'].append((sec, m, d['spell'], 0))
            elif k == 'death.died': f['deaths'].append((sec, m, d.get('killer_entry')))
            elif k == 'death.revived': f['revives'].append((sec, m, d))
            elif k == 'wipe.wipe': f['wipes'].append((sec, d))
            elif k == 'consumable.used': f['pots'].append((sec, m, d['category'], d.get('hp'), d.get('mana'))); (d.get('mana') is not None and m == 'Resto' and f['mana'].append((sec, d['mana'])))
            elif k == 'trinket.used': f['pots'].append((sec, m, 'trinket', d['item'], None))
            elif k == 'pull.capacity': d['result'] in ('decide', 'outcome', 'ahead') and f['cap'].append((sec, d))
            elif k == 'pull.chain': f['chain'].append((sec, d))
            elif k == 'pull.stand': f['stand'].append((sec, d))
            elif k == 'pull.leftover': f['left'].append((sec, d)); f['mana'].append((sec, d.get('healer_mana_pct')))
            elif k == 'controller.lust_schedule': f['lust'].append((sec, d))
            elif k == 'timeline.group_cooldown': f['gcd'].append((sec, m, d))
            elif k == 'controller.order': f['orders'].append((sec, m, d))
            elif k == 'recovery.call': f['calls'].append((sec, d))
            elif k == 'metrics.aura': d.get('spell') in (2825, 57724, 57723, 264689) and f['auras'].append((sec, m, d['what'], d['spell']))
            else: f['other'].append((sec, m, k, d))
        f['enc'] = [(e[0], (e[1] - t0) / 1000, (e[2] - t0) / 1000 if e[2] else None, e[3]) for e in c.execute('select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms', (r, inst, t0))]
        out.append(f)
    pickle.dump(out, open(W / f'pk/{key}-{r}.pkl', 'wb')); return key, r, [(f['s'], f['lv'], len(f['cap'])) for f in out]
if __name__ == '__main__':
    J = [(k, db, r) for k, (db, rs) in SETS.items() for r in rs if len(sys.argv) < 2 or k in sys.argv[1:]]
    with ProcessPoolExecutor(5) as ex:
        for x in ex.map(one, J): print(*x, flush=True)
