"""beacons.py: what each bearer pair would have received of the recorded direct heals: 10.5 % of each heal's amount goes to a bearer that is not its target, up to what it misses then (last health
reading, plus nothing). Also what the recorded bearers received, and how often each member was the lowest one."""
import collections as C,itertools as I,bisect
import ev,keys
DIRECT={19750:1,82326:1,85673:1,25914:1,447246:1,85222:.5}
R=C.Counter();RO=C.Counter();S=C.Counter();M=0;hl=C.Counter();FL=C.Counter();FA=C.Counter()
for P in ev.load():
    o=keys.build(P);M+=o['end']/60; cur={}
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if t>o['end']: break
        if f=='damage' and y=='taken' and w in P['mem']: cur[w]=(d['hp'],d['max_hp'])
        elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'):
            m=int(d['target_guid'].split('-')[-1],16); 
            if m not in P['mem']: continue
            if w==P['g'] and d['spell']==53652: R[P['mem'][m]]+=d['effective'];RO[P['mem'][m]]+=d['overheal']
            if w==P['g'] and d['spell'] in DIRECT:
                hl[P['mem'][m]]+=d['amount']
                for x,(h,mx) in cur.items():
                    if x!=m and h>0: S[P['mem'][x]]+=min(d['amount']*.105*DIRECT[d['spell']],mx-h)
            cur[m]=(d['target_hp'],d['target_max_hp'])
print('recorded transfer 53652, k a minute effective',{k:round(v/M/1e3) for k,v in R.most_common()},'overheal %',{k:round(100*RO[k]/(RO[k]+R[k])) for k in R})
print('direct heals by member k a minute',{k:round(v/M/1e3) for k,v in hl.most_common()})
print('a beacon standing on it all the time would have received, k a minute effective',{k:round(v/M/1e3) for k,v in S.most_common()})
for a,b in I.combinations(['Blood','Arms','Elemental','Subtlety'],2): print(a,b,round((S[a]+S[b])/M/1e3))
