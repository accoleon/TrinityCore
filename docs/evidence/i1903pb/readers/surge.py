"""Cryo Surge 1239860 bearers: applications, who, how long, removed by, next application; ticks by bearer or neighbour: surge.py DB:RUN..."""
import json,sys,sqlite3
from collections import defaultdict as D, Counter
import statistics as st
L=json.load(open('logs.json')); tot=Counter()
def out(tag,A,ticks,rev):
    # A: list (t0,t1,who,by) ; ticks: (t,who)
    dur=[b-a for a,b,_,_ in A]; own=nb=mult=0; prev=None; per=D(int)
    for t,w in ticks:
        B=[x for x in A if x[0]-.3<=t<=x[1]+.3]
        if any(x[2]==w for x in B): own+=1
        else: nb+=1
    A=sorted(A); nx=[A[j+1][0]-A[j][1] for j in range(len(A)-1) if A[j+1][0]-A[j][1]<4]
    print(tag,'apps',len(A),'per rev-s %.3f'%(len(A)/max(1,rev)),'dur med %.1f max %.1f'%(st.median(dur),max(dur)) if dur else '','by',dict(Counter(x[3] for x in A)),'ticks own',own,'neighbour',nb,'again <4s of removal',len(nx))
for run,r in L.items():
    T=lambda t:(t-r['t0'])/1000; npc={a['id']:a for a in r['meta']['masterData']['actors']}
    op={};A=[]
    dp={(e['targetID'],round(T(e['timestamp']),1)):e['sourceID'] for e in r['dispels'] if e.get('extraAbilityGameID')==1239860}
    for e in sorted(r['debuffs'],key=lambda e:e['timestamp']):
        if e['abilityGameID']!=1239860: continue
        k=e['targetID'];t=T(e['timestamp'])
        if e['type']=='applydebuff': op[k]=t
        elif e['type']=='removedebuff' and k in op:
            by=[s for (q,tt),s in dp.items() if q==k and abs(tt-t)<.3]; A.append((op.pop(k),t,k,('self' if by[0]==k else 'other') if by else 'end'))
    tk=[(T(e['timestamp']),e['targetID']) for e in r['taken'] if e['abilityGameID']==1239871]
    F=D(lambda:[9e9,0])
    for e in r['taken']+r['ecasts']+r['edebuffs']:
        for s,i in ((e.get('sourceID'),e.get('sourceInstance',1)),(e.get('targetID'),e.get('targetInstance',1))):
            if npc.get(s,{}).get('gameID')==241876: f=F[s,i]; t=T(e['timestamp']); f[0]=min(f[0],t); f[1]=max(f[1],t)
    out(run+' +%d'%r['level'],A,tk,sum(b-a for a,b in F.values()))
for a in sys.argv[1:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        O={};A=[]
        for t,ty,pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended','cast') order by id",(run,i)):
            d=json.loads(pl)
            if d.get('aura')!=1239860: continue
            t=(t-s)/1000
            if ty=='applied': O[d['app']]=[t,None,d['target_guid'],'end']
            elif d['app'] in O:
                if ty=='cast' and d.get('result')=='removed': O[d['app']][3]='self' if d['dispeller_guid']==d['target_guid'] else 'other'
                elif ty=='ended': O[d['app']][1]=t
        A=[tuple(x) for x in O.values() if x[1]]
        tk=[((t-s)/1000,g) for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871',(run,i))]
        rv=c.execute("select sum(end_ms-begin_ms)/1000.0 from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and u.entry=241876",(run,i)).fetchone()[0]
        out(rt+' i%d'%i,A,tk,rv)
        if i==9: print('   i9 985-1004:',[(round(x[0],1),round(x[1],1),x[2],x[3]) for x in sorted(A) if 985<x[0]<1004], 'Shaman guid',c.execute('select guid from keystone_member where keystone_run=? and spec=262',(k,)).fetchone())
