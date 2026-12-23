"""Damage done, damage taken and healing a second in 20 s bins: the logged group before its first boss, and the two +24 wipes."""
import json,pickle,collections
R='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/'
r=json.load(open(R+'ref.json'))
# done: t, who, npc, instance, spell, amount; taken: t, who, npc, spell, removed, absorbed, hp, max; heal: t, by, on, spell, amount, absorb
d=collections.Counter();t=collections.Counter();h=collections.Counter()
for x in r['done']: d[int(x[0]//20)*20]+=x[5] or 0
for x in r['taken']: t[int(x[0]//20)*20,x[1]=='Blood']+=(x[4] or 0)+(x[5] or 0)
for x in r['heal']:
    if not x[5]: h[int(x[0]//20)*20]+=x[4]
print('M a second: damage done | taken with absorbs, tank | the other four | healing without absorbs\nlogged group')
for s in range(0,480,20): print(f'{s:5} {d[s]/2e7:7.2f} {t[s,True]/2e7:6.2f} {t[s,False]/2e7:6.2f} {h[s]/2e7:6.2f}')
for k,f,e2 in(('bb',340,460),('bd',290,430)):
    P=pickle.load(open(f'{R}p/{k}.pkl','rb'));d=collections.Counter();t=collections.Counter();h=collections.Counter();n=collections.defaultdict(set)
    for e in P['ev']:
        if not f<=e[0]<e2: continue
        s=int((e[0]-f)//20)*20+f;m=P['mem'].get(e[1],'-');p=e[4]
        if e[2]=='damage' and e[3]=='done': d[s]+=p.get('amount',0)
        if e[2]=='damage' and e[3]=='taken':
            t[s,m[:4]=='Bloo']+=p.get('health_removed',0)+p.get('absorbed',0)
        if e[2]=='heal' and e[3]=='done': h[s]+=p.get('effective',0)
        if e[2]=='damage' and e[3]=='done': n[s].add(p.get('target_guid'))
    print(k)
    for s in range(f,e2,20): print(f'{s:5} {d[s]/2e7:7.2f} {t[s,True]/2e7:6.2f} {t[s,False]/2e7:6.2f} {h[s]/2e7:6.2f}  struck {len(n[s])}')
