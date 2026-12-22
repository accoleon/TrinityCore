"""mech.py DB:RUN ... : over all recorded fight of the Arms Warriors: Cleaves on 3+ creatures without a Slam or Heroic Strike in 0.2-0.9 s; Slayer's Strike after a Cleave by creatures struck; Cleaves that struck nothing;
Master of Warfare upgrades a use of Overpower, Execute, Mortal Strike (struck times 0.4 s apart); un-pulled creatures an area struck (Group.pull.open_hit)"""
import sys,sqlite3,json,collections as Co,bisect
for a in sys.argv[1:]:
    f,run=a.rsplit(':',1); c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); nm=dict(c.execute('select guid,name from bot'))
    K=Co.Counter();SS=Co.defaultdict(lambda:[0,0]);up=use=0; dead=cast=0
    for g in [g for g,n in nm.items() if n.startswith('Tretrar')]:
        dm=Co.defaultdict(list)
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done' order by t",(run,g)):
            d=json.loads(p); dm[d['spell']].append((t,d['target_guid']))
        cl=[]
        for t,q in dm[845]:
            if cl and t-cl[-1][0]<60: cl[-1][1].add(q)
            else: cl.append((t,{q}))
        h=sorted({t for t,_ in dm[1464]+dm[1269383]}); s=sorted(t for t,_ in dm[445579])
        near=lambda L,t,a,b:(lambda i:i<len(L) and L[i]<t+b)(bisect.bisect_left(L,t+a))
        for t,q in cl:
            n=len(q)
            if n>=3: K['slam' if near(h,t,-60,900) else 'no slam']+=1
            b='1-2' if n<3 else '3-5' if n<6 else '6-9' if n<10 else '10+'; SS[b][0]+=1; SS[b][1]+=near(s,t,-60,750)
        ct=[t for t,_ in cl]
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' order by t",(run,g)):
            d=json.loads(p)
            if d['spell']==845: cast+=1; dead+=not near(ct,t-d.get('read_ms',0),-300,500)
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='metrics' and type='aura' order by t",(run,g)):
            d=json.loads(p)
            if d['spell']==1269391 and d['what']=='apply': up+=1
        for sp in(7384,260798,12294):
            l=-9999
            for t,_ in dm[sp]:
                if t-l>400: use+=1
                l=t
    oh=Co.Counter((json.loads(p).get('spell')) for p, in c.execute("select payload from event where run_id=? and feature='pull' and type='open_hit'",(run,)))
    print(a[-22:],dict(K),'without %.2f'%(K['no slam']/max(1,sum(K.values()))),'strike after Cleave',{b:'%.2f of %d'%(v[1]/v[0],v[0]) for b,v in sorted(SS.items())},'| Cleaves on nothing %d of %d'%(dead,cast),'| upgrades %d in %d uses %.3f'%(up,use,up/max(1,use)),'| open_hit',dict(oh))
