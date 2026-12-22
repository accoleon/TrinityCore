import sqlite3,json,sys,collections,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); nm=dict(c.execute('select guid,name from bot'))
R=collections.defaultdict(list);T=collections.defaultdict(list);A=collections.Counter();C=collections.defaultdict(collections.Counter);D=collections.defaultdict(list);H=collections.Counter();seen=set();N=0
SN={}
for run in map(int,sys.argv[2:]):
  for e,o,en in c.execute('select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms',(run,)).fetchall():
    pl={g:s for g,s in c.execute('select guid,spec from encounter_player where encounter=?',(e,))}
    p=(run,nm[next(iter(pl))][-2:])
    if p in seen: continue
    seen.add(p);N+=1
    q=','.join(map(str,pl)); ev=[(g,t-o,ty,json.loads(x)) for g,t,ty,x in c.execute(f"select guid,t,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and type in('taken','cast_verified','cast_unverified','cast','done') order by t",(run,o,en))]
    b=[]
    for g,t,ty,x in ev:
        if ty=='taken' and x.get('spell')==1234681 and x['kind']=='spell' and (not b or t-b[-1]>20000): b.append(t)
    for n,bt in enumerate(b[:2],1):
        for g,t,ty,x in ev:
            s=pl[g]
            if ty=='taken' and x.get('spell')==1234681 and abs(t-bt)<400 and x['kind']=='spell':
                R[(n,s)].append((x['original'],x['absorbed'],x['max_hp'])); 
                for a in (x.get('absorbs')or'').split(','):
                    if a: i,v=a.split(':');A[(n,int(i))]+=int(v)
                k=','.join(sorted({str(y.get('spell')) for gg,tt,yy,y in ev if gg==g and yy.startswith('cast') and bt-8000<tt<=bt and y.get('spell') in(97462,98008,108280,61336,22812,118038,1966,5277,31224,108271,115203,190456,202168,23920,462854,108270)})); C[(n,s)][k]+=1
            elif ty=='taken' and x.get('spell')==1234681 and 400<t-bt<11000: T[(n,s)].append((x['original'],x['absorbed']))
    ds=[(t,g,sp) for t,g,sp in c.execute('select t_ms-?,guid,spell from encounter_death where encounter=? order by 1',(o,e))]
    print(run,p[1],'bellows',[round(x/1000,1) for x in b],'deaths',[(round(t/1000,1),pl.get(g),sp) for t,g,sp in ds])
for n in(1,2):
    print('== bellow',n,'absorbs k total:',[(i,round(v/1e3)) for (m,i),v in A.most_common(30) if m==n][:10],'pulls',N)
    for (m,s),r in sorted(R.items(),key=str):
        if m==n:
            t=T[(m,s)]; print(s,'n',len(r),'hit after mit',round(st.median(x[0] for x in r)/1e3),'k abs',round(st.mean(x[1] for x in r)/1e3),'max',round(st.median(x[2] for x in r)/1e3),'| ticks',round(len(t)/len(r),1),'after',round(st.median([x[0] for x in t] or [0])/1e3),'abs',round(st.mean([x[1] for x in t] or [0])/1e3),'|',C[(m,s)].most_common(4))
