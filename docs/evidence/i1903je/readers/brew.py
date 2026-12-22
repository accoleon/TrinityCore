"""brew.py DB,RUN,PKL..: the tank from -20 s to 0: lowest health, its brews and potion with health at the cast, and which were ready at the lowest (from the last cast's own cooldown_ms, from -400 s on)"""
import sys; sys.path.insert(0,'rd')
from common import *
B={115203:'Fortifying',1241059:'Infusion',322507:'Celestial Brew',119582:'Purifying',115399:'Black Ox',322101:'Expel Harm'}
for a in sys.argv[1:]:
    db,run,pk=a.split(','); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for n,P in pickle.load(open(pk,'rb')).items():
        g=P['guid']['tank'];T=P['T']; H=[(x[0],round(100*x[11]/x[8])) for x in P['taken'] if x[1]=='tank' and x[8] and x[11] is not None]
        D=[(h,t) for t,h in H if -20<=t<=0.5]; lo=min(D) if D else (None,None); K=[]
        for t,f,p in c.execute("select t,feature,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='cooldown' and type='cast') or feature='consumable') order by t",(int(run),g,T-400000,T+30000)):
            d=json.loads(p); s=(t-T)/1000
            if d.get('spell') in B: K.append((s,B[d['spell']],d.get('cooldown_ms',0)/1000))
            elif f=='consumable' and 'Health' in p: K.append((s,'health potion',300))
        inn=[(round(s,1),k,([h for t,h in H if t<=s] or [None])[-1]) for s,k,_ in K if -20<=s<=0.5]
        last={}
        for s,k,cd in K:
            if lo[1] is not None and s<lo[1]: last[k]=(s,cd)
        rdy=[k for k in ('Fortifying','Infusion') if lo[1] is not None and (k not in last or last[k][0]+last[k][1]<=lo[1])]
        print(n,'lowest',lo[0],'at',None if lo[1] is None else round(lo[1],1),'| cast in the draw',inn,'| ready at the lowest',rdy,'| Fortifying in stand',[round(s,1) for s,k,_ in K if k=='Fortifying' and s>0.5][:1])
