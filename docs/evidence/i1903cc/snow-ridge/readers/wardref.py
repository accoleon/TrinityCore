from common import *
# seconds a Rumbling Ward stands (first to last pulse of one cast) and pulses a cast: logs and ours
for r in REFS:
    R=ref(r); lo,sn,hi,dd=refwin(R); pl=R.players()
    ev=sorted(R.fs(e['timestamp']) for e in R.events('DamageTaken','Friendlies',sn,hi,check=False) if e.get('abilityGameID')==1296519 and e.get('targetID') in pl)
    c=[]
    for t in ev:
        if c and t-c[-1][1]<3.2: c[-1][1]=t
        else: c.append([t,t])
    l=sorted(b-a for a,b in c); print(r,'wards %d (%.2f/min)'%(len(l),len(l)*60/(hi-sn)),'last s med %.1f p90 %.1f max %.1f'%(l[len(l)//2],l[int(len(l)*.9)],l[-1]))
for n,rn in SETS+[(LIVE,int(a)) for a in sys.argv[1:]]:
    l=[];m=0;long_=Counter()
    for k in keys(n,rn):
        if not k.snow: continue
        m+=(k.hi-k.snow)/60000; c=[]
        for t, in k.q("select distinct t from damage_taken where run_id=? and instance_id=? and spell=1296519 and t between ? and ? order by t",rn,k.inst,k.snow,k.hi):
            if c and t-c[-1][1]<3200: c[-1][1]=t
            else: c.append([t,t])
        l+=[(b-a)/1000 for a,b in c]
    l.sort(); print(n[-8:],rn,'wards %d (%.2f/min)'%(len(l),len(l)/m),'last s med %.1f p90 %.1f max %.1f'%(l[len(l)//2],l[int(len(l)*.9)],l[-1]),'over 12 s: %d (%.2f/min)'%(sum(x>12 for x in l),sum(x>12 for x in l)/m))
