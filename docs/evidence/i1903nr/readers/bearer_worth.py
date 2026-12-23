"""bearer_worth.py: whom a standing beacon serves most in the recorded keys: seconds under 50 / 35 % by member, deaths by member, and the damage a beacon's 3rd part (Light's Protection) would prevent, all and in the
5 s windows that end under 35 % or in death"""
import ev,keys,collections as C
U=C.Counter();V=C.Counter();D=C.Counter();M=0;W=C.Counter();FL=C.Counter();FT=C.Counter()
for P in ev.load():
    o=keys.build(P);M+=o['end']/60;cur={};last=0;buf=C.defaultdict(list);dead={}
    for t,g in o['died']: D[P['mem'][g]]+=1
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if t>o['end']: break
        for m,h in cur.items():
            if dead.get(m,0)>t: continue
            if 0<h<50:U[P['mem'][m]]+=t-last
            if 0<h<35:V[P['mem'][m]]+=t-last
        last=t
        if f=='death' and y=='died' and w in P['mem']: dead[w]=t+60
        if f=='damage' and y=='taken' and w in P['mem']:
            cur[w]=100*d['hp']/d['max_hp']; buf[w].append((t,d['damage']+d['absorbed']))
            if cur[w]<35: W[P['mem'][w]]+=sum(v for u,v in buf[w] if t-u<=5); buf[w]=[]
        elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'):
            cur[int(d['target_guid'].split('-')[-1],16)]=100*d['target_hp']/d['target_max_hp']
            if w==P['g'] and d['spell']==19750: FL[d['target'][:4]]+=d['effective'];FT[d['target'][:4]]+=d['amount']
print('seconds a minute under 50 %',{k:round(v/M,2) for k,v in U.most_common()},'under 35 %',{k:round(v/M,2) for k,v in V.most_common()},'deaths',dict(D))
print('damage k a minute in the 5 s before a member stands under 35 %',{k:round(v/M/1e3) for k,v in W.items()})
print('Flash of Light effective, amount k a minute',{k:(round(FL[k]/M/1e3),round(FT[k]/M/1e3)) for k in FT})
