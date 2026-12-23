"""heals.py SQLITE RUN: per decision (to the next one of the instance) what the enemies got back from interruptible healing casts: projected and recorded, M health; per finished cast its ticks, creatures reached, gain and the share of maximum."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); D=C.defaultdict(list); H=C.defaultdict(list)
for t,p in c.execute("select t,payload from event where run_id=? and type='capacity' and payload like '%\"decide\"%' order by id",(run,)):
    p=json.loads(p); D[p['instance_id']].append((t,p))
for t,p in c.execute("select t,payload from event where run_id=? and type='enemy_heal' order by id",(run,)):
    p=json.loads(p)
    if p['spell']==1297696: H[p['instance_id']].append((t,p))
tp=tr=0; ps=C.Counter()
for i,L in sorted(D.items()):
    casts=[]; last={}
    for t,p in H[i]:
        g=p['caster_guid']
        if g not in last or t-last[g][0]>7000: last[g]=[t,0,set(),0,C.Counter()]; casts.append(last[g])
        x=last[g]; x[1]+=p['gain']/1e6; x[4][round(t/500)]+=1; x[3]+=p['heal']/1e6
    for k,(t,p) in enumerate(L):
        e=L[k+1][0] if k+1<len(L) else t+300000
        z=[x for x in casts if t<=x[0]<e]
        if p['casts_begun'] or z:
            print(i%10,'+%d'%p['key_level'],p['chosen'],p['beside'],'begun %d finished %.1f healed %.1f'%(p['casts_begun'],p['casts_finished'],p['casts_healed']/1e6),'| recorded finished',len(z),'healed %.1f'%sum(x[1] for x in z),[(round((x[0]-t)/1000),len(x[4]),max(x[4].values()),round(x[1],1),round(x[3],1)) for x in z]); ps[p['key_level'],'p']+=p['casts_healed']/1e6; ps[p['key_level'],'r']+=sum(x[1] for x in z)
            ps[p['key_level'],'nf']+=p['casts_finished'];ps[p['key_level'],'rf']+=len(z)
print(ps)
