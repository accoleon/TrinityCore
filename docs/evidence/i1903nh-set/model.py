"""Point 2: the recorded projections with the +20 rows and the walk's pace: python3 model.py. The logged chance times the model's own change (deaths added up, new over old)."""
import json,re,collections,math
T='/home/accoleon/wowmidnight/stacks/active/i1903nh/tree'
NM={9:'log-24953478',10:'log-23351536',11:'log-24460440',12:'log-23320902',15:'log-27677950'}
import loadlib
K=[k for s in ('i1903ne','i1903nd') for k in loadlib.keys(s) if k['route'] in NM.values()]
json.dump(K,open('keys.json','w')); json.dump([],open('gathers.json','w'))
import replaylib as rl
rl.RID.update({v:k for k,v in NM.items()}); OLD=dict(rl.INC); NEW=dict(OLD); m=rl.MULT
for e,o in ((241813,14996),(241816,64593),(245855,123589),(241814,7732)): t,_,s,c=OLD[e]; NEW[e]=(t,o/m,s,c)
raw=lambda k,r:None
def run(k,d,t,inc,walks):
    rl.INC.clear(); rl.INC.update(inc); rl.L.walks(walks); got=[]
    j,p=rl.L.joined,rl.L.plan
    class W:
        def __getattr__(s,n):
            f=getattr(L0,n)
            if n=='joined': return lambda *a:(f(*a[:7],a[7] if not walks else 12.,a[8]),got.append(('j',list(a[8]))))
            if n=='plan': return lambda *a:(f(*a),got.append(('p',list(a[12]))))
            return f
    L0=rl.L; rl.L=W()
    try: x=rl.evaluate(k,dict(t=t,pulls=d['route_pulls'],n=d['chosen'],beside=d['beside'],c=min(d['proj_death_chance'],.99),died=0,key=[0,0]),0.)
    finally: rl.L=L0
    return (got[0][1][0],x) if x and got else (None,None)
S=collections.defaultdict(lambda:[0,0.,0.,0.,0]); 
for k in K:
    for t,d in k['decide']:
        if t>260 or d['chosen']<7 : continue
        kind='beside >=8' if d['beside']>=8 else 'alone' if not d['beside'] else None
        if not kind: continue
        a,x0=run(k,d,t,OLD,0); b,x1=run(k,d,t,NEW,0); c,x2=run(k,d,t,NEW,1)
        if not a: continue
        D=-math.log(max(1e-3,1-min(d['proj_death_chance'],.99))); f=lambda q:1-math.exp(-D*q/a)
        died=[round(q-t) for q,g in k['died'] if 0<q-t<=120]
        s=S[kind]; s[0]+=1; s[1]+=d['proj_death_chance']; s[2]+=f(b); s[3]+=f(c); s[4]+=bool(died)
        print(k['set'][-2:],k['route'][4:],round(t),kind,'n',d['chosen'],'logged %.2f rows %.2f rows and walk %.2f'%(d['proj_death_chance'],f(b),f(c)),x0['kind'],x0['sizes'],'->',x2['kind'],x2['sizes'],'deaths after',died[:6])
for q,s in S.items(): print(q,'gathers',s[0],'expected with a death: logged %.1f, rows %.1f, rows and walk %.1f; seen %d'%tuple(s[1:]))
