import json,sys
sys.path.insert(0,'/tmp/nc')
K={(k['set'],k['inst']):k for k in json.load(open('/tmp/nc/keys.json'))}
S=json.load(open('/tmp/nc/gathers.json'))
for r in S:
    d=next(d for t,d in K[tuple(r['key'])]['decide'] if t==r['t']); r.update({f:d.get(f) or 0 for f in('group_ready','burst_ready','lust','lust_left_s','key_level')})
def show(l,f):
    x=[r for r in S if f(r)]; print(f'{l:42} n {len(x):3} expected {sum(r["c"] for r in x):5.1f} seen {sum(r["died"]>0 for r in x)} deaths {sum(r["died"] for r in x)} sets', {s:(sum(r['c'] for r in x if r['ma']==m).__round__(1),sum(r['died']>0 for r in x if r['ma']==m)) for s,m in(('ma',1),('lq',0))})
fr=lambda r:not r['beside']
show('fresh, first gather',lambda r:fr(r) and r['t']<30)
show('fresh, later',lambda r:fr(r) and r['t']>=30)
show('fresh later, lust',lambda r:fr(r) and r['t']>=30 and r['lust'])
show('fresh later, group ready',lambda r:fr(r) and r['t']>=30 and r['group_ready'])
show('fresh later, group not ready',lambda r:fr(r) and r['t']>=30 and not r['group_ready'])
show('fresh later, burst>=.67',lambda r:fr(r) and r['t']>=30 and r['burst_ready']>=.66)
show('fresh later, burst<.67',lambda r:fr(r) and r['t']>=30 and r['burst_ready']<.66)
show('beside, group ready',lambda r:not fr(r) and r['group_ready']); show('beside, not',lambda r:not fr(r) and not r['group_ready'])
show('beside, total>22',lambda r:not fr(r) and r['beside']+r['n']>22); show('beside, <=22',lambda r:not fr(r) and r['beside']+r['n']<=22)
place=lambda r:int(r['pulls'].split('.')[0])
for a,b in((1,1),(6,13),(14,24),(25,28),(29,33),(34,99)): show(f'route pulls {a}-{b}',lambda r:a<=place(r)<=b and r['t']>=0)
