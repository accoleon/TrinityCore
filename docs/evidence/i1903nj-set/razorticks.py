"""Razor Dive 1238439 on a member that is no tank: per bout (ticks up to 2.5 s apart) seconds, ticks, first and last tick, sum, in % of the member's health; deaths. Logs, then ours."""
import sys,collections,sqlite3,statistics as st
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
def bouts(tag,ev):  # ev: member -> [(t,pct,unmit)]
    out=[]
    for m,v in ev.items():
        v.sort(); cur=[]
        for q in v+[(1e9,0,0)]:
            if cur and q[0]-cur[-1][0]>2.5:
                out.append((cur[0][0],m,cur[-1][0]-cur[0][0],len(cur),[round(c[1]) for c in cur],sum(c[1] for c in cur),[round(c[2]) for c in cur])); cur=[]
            cur.append(q)
    out.sort(); L=[b for b in out if b[3]>=3]
    print(tag,'bouts',len(L),'median ticks',st.median([b[3] for b in L]) if L else 0,'median sum %',round(st.median([b[5] for b in L])) if L else 0,'>=100%:',sum(b[5]>=100 for b in L),'max tick median',st.median([max(b[4]) for b in L]) if L else 0,'mean tick',round(st.mean([x for b in L for x in b[4]]),1) if L else 0)
    for b in L[:0 if '-q' in sys.argv else 14]: print('   ',round(b[0]),str(b[1])[-4:],f"{b[2]:.0f}s n{b[3]} sum {b[5]:.0f}%",b[4])
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); tank=x.by_role('tank')[0]; ev=collections.defaultdict(list)
    for e in x.events('DamageTaken','Friendlies',0,260,check=False):
        if e.get('abilityGameID')==1238439 and e['targetID']!=tank:
            mx=e.get('maxHitPoints') or 1e9
            if mx<5e5: mx=1e9
            ev[e['targetID']].append((x.fs(e['timestamp']),100*(e.get('amount',0)+e.get('absorbed',0))/mx,100*(e.get('unmitigatedAmount') or 0)/mx))
    bouts('log '+r,ev)
c=sqlite3.connect('file:/tmp/nj/nh/bots-events.sqlite?mode=ro',uri=True)
for inst,s0,rt,k in c.execute('select instance_id,started_ms,route,id from keystone_run where run_id=4 order by route').fetchall():
    ev=collections.defaultdict(list)
    for t,g,h,a,mx,o in c.execute("select t,guid,health_removed,absorbed,max_hp,original from damage_taken where run_id=4 and instance_id=? and spell=1238439 and t<? and guid not in (select guid from keystone_member where role='tank')",(inst,s0+260000)): ev[g].append(((t-s0)/1000,100*((h or 0)+(a or 0))/(mx or 1e9),100*(o or 0)/(mx or 1e9)))
    bouts('ours '+rt+' i%d'%inst,ev)
