"""Celestial Infusion 1241059 at The Hoardmonger and over the run: casts, intervals, and what gives the cooldown back.
Usage: ci.py SCRATCH_DIR"""
import sqlite3,json,collections,statistics as st,sys
S=sys.argv[1]
for code in('Rq8vjW6TXLaMwYPA','vR8tTGzc4XkYZJBN','GTX9FJpVA7yBbQYc'):
    o=json.load(open(f'{S}/ref-{code}.json')); T=o['tank'][0]; N={int(k):v[0] for k,v in o['ab'].items()}
    hm=[int(a) for a,v in o['ac'].items() if v['name']=='The Hoardmonger']
    boss=[d['timestamp'] for d in o['dt'] if d.get('sourceID') in hm]; a,b=min(boss),max(boss)
    dur=(o['meta']['endTime']-o['meta']['startTime'])/6e4
    for nm,lo,hi in(('run',0,9e15),('The Hoardmonger',a,b)):
        m=dur if nm=='run' else (b-a)/6e4
        cs=[c for c in o['cs'] if c['type']=='cast' and lo<=c['timestamp']<=hi]; c=collections.Counter(x['abilityGameID'] for x in cs)
        t=[x['timestamp']/1000 for x in cs if x['abilityGameID']==1241059]
        av=collections.Counter(d.get('hitType') for d in o['dt'] if d['abilityGameID']==1 and lo<=d['timestamp']<=hi)
        print(code[:4],nm,'%.1f min'%m,{N.get(s,s):round(c[s]/m,2) for s in(1241059,119582,121253,100780,205523,115399,115181,132578)},'intervals',[round(y-x) for x,y in zip(t,t[1:])][:14] if nm!='run' else 'median %.0f'%st.median(y-x for x,y in zip(t,t[1:])),'dodge/min %.1f swings/min %.1f'%(av[7]/m,sum(av.values())/m))
for db in('df','dg','dj'):
    q=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True)
    agg=collections.Counter(); mins=0; iv=[]; n=0
    for g, in q.execute('select guid from bot where class=10').fetchall():
        w=[]; dod=[]
        for t,p in q.execute("select t,payload from event where type='taken' and guid=?",(g,)):
            x=json.loads(p)
            if x.get('source_entry')==241812: w.append(t)
            if x['spell']==0: dod.append((t,x['outcome']))
        if len(w)<20: continue
        # one attempt per block
        seg=[]; s=w[0]
        for a,b in zip(w,w[1:]+[9e15]):
            if b-a>25000: seg.append((s,a)); s=b
        cs=[(t,json.loads(p)['spell']) for t,p in q.execute("select t,payload from event where feature='rotation' and type='cast_verified' and guid=?",(g,))]
        for a,b in seg:
            if b-a<40000: continue
            n+=1; mins+=(b-a)/6e4
            for t,sp in cs:
                if a-2000<=t<=b: agg[sp]+=1
            for t,oc in dod:
                if a<=t<=b: agg['swing']+=1; agg['dodge']+=oc=='dodge'
            ts=[t for t,sp in cs if sp==1241059 and a-2000<=t<=b]; iv+=[(y-x)/1000 for x,y in zip(ts,ts[1:])]
    if mins: print(db,'The Hoardmonger',n,'attempts %.1f min'%mins,{k:round(agg[s]/mins,2) for k,s in(('Celestial Infusion',1241059),('Purifying Brew',119582),('Keg Smash',121253),('Tiger Palm',100780),('Blackout Kick',205523),('Black Ox Brew',115399),('dodge','dodge'),('swing','swing'))},'interval',[round(x,1) for x in st.quantiles(iv,n=4)] if len(iv)>3 else iv)
