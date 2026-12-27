"""ourov.py ARCHIVE [LO HI]: every run of seconds with Razor Dive 1238439 and Feast of Misery 1238725 on one member (no tank), in ours: health, standing covers, what was ready, own casts before."""
import sys,sqlite3,json
from collections import defaultdict,Counter
from statistics import median
DIVE,FEAST=1238439,1238725
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); LO,HI=(float(sys.argv[2]),float(sys.argv[3])) if len(sys.argv)>3 else (0,420)
NM=next((x[3:] for x in sys.argv if x.startswith('nm=')),'')
SP={250:'Blood',65:'Holy',71:'Arms',262:'Ele',261:'Sub'}
OWN={262:{108271:'AstralShift'},65:{498:'DivProt',642:'DivShield'},71:{118038:'DiebySword',97462:'Rally'},261:{5277:'Evasion',31224:'Cloak',1966:'Feint',185311:'CrimsonVial'}}
AURA={108271:'AS',498:'DP',403876:'DP',642:'DS',118038:'DbtS',97463:'Rally',5277:'Eva',31224:'Cloak',1966:'Feint',6940:'BoSac',1022:'BoP',31821:'AM',325174:'SLT',185311:'Vial',386208:'DefSt',47585:'Disp'}
tot=[];per=defaultdict(lambda:[0,0,0]);verbose='-v' in sys.argv
for k,run,st,en in c.execute('select id,run_id,started_ms,ended_ms from keystone_run order by id').fetchall():
    mem=c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,)).fetchall()
    for g,n,s in mem:
        if s==250 or (NM and n[-2] not in NM): continue
        hs=c.execute('select t,spell,damage,absorbed,hp,max_hp,killed from damage_taken where guid=? and run_id=? and t between ? and ? order by t',(g,run,st+LO*1000-12000,st+HI*1000+5000)).fetchall()
        d=defaultdict(set)
        for h in hs:
            if h[1] in (DIVE,FEAST): d[(h[0]-st)//1000].add(h[1])
        secs=sorted(t for t,v in d.items() if len(v)==2 and LO<=t<=HI)
        if not secs: continue
        runs=[[secs[0],secs[0]]]
        for t in secs[1:]:
            if t-runs[-1][1]<=2: runs[-1][1]=t
            else: runs.append([t,t])
        sm=c.execute('select t,hp,max_hp from member_sample where guid=? and run_id=? and t between ? and ? order by t',(g,run,st+LO*1000-9000,st+HI*1000+9000)).fetchall()
        au=c.execute('select t,spell,what,duration_ms,caster from member_aura where guid=? and run_id=? and t between ? and ? order by t',(g,run,st-60000,st+HI*1000+9000)).fetchall()
        press=[((t-st)/1000,sp) for t,sp,w,du,ca in au if sp in AURA and w==0]
        for a,b in runs:
            A,B=st+a*1000,st+b*1000+1000
            pts=[(t,100*hp/mx) for t,hp,mx in sm if mx]+[(h[0],100*h[4]/h[5]) for h in hs if h[5] and h[4] is not None]; pts.sort()
            pre=[p for t,p in pts if t<A]; lo=min([p for t,p in pts if A<=t<=B+1500] or [0])
            stand={}
            for t,sp,w,du,ca in au:
                if t>B: break
                if sp in AURA:
                    if w in (0,1,3): stand[AURA[sp]]=t
                    elif t<A+300: stand.pop(AURA[sp],None)
            dead=any(h[6] and A<=h[0]<=B+3000 for h in hs)
            pr=[(round(t-a,1),AURA[x]) for t,x in press if a-30<=t<=b+3]
            low25=sum(1 for t,p in pts if 0)
            tot.append((n[-2:],a,b,SP[s],pre[-1] if pre else 100,lo,sorted(stand),dead,pr,sum((h[2] or 0)+(h[3] or 0) for h in hs if A<=h[0]<B)/((B-A)/1000)/1000,max((h[5] or 1) for h in hs)))
            q=per[SP[s]]; q[0]+=1; q[1]+=bool(stand); q[2]+=b-a+1
nk=c.execute('select count(*) from keystone_run').fetchone()[0]
print(sys.argv[1].split('/')[-1],f'{LO:.0f}-{HI:.0f} s: keys {nk} overlaps {len(tot)} seconds {sum(x[2]-x[1]+1 for x in tot)} ({sum(x[2]-x[1]+1 for x in tot)/max(nk,1):.2f} a key) covered {sum(bool(x[6]) for x in tot)} hp0 median {median(x[4] for x in tot):.0f} low median {median(x[5] for x in tot):.0f} under 25: {sum(x[5]<25 for x in tot)} dead {sum(x[7] for x in tot)}; seconds uncovered {sum(x[2]-x[1]+1 for x in tot if not x[6])}; per spec',dict(per))
print("   overlaps by cover: ",Counter((x[3],"+".join(x[6]) or "none") for x in tot).most_common(14))
if verbose:
    for x in sorted(tot,key=lambda x:(x[5])): print(f"  {x[0]} {x[1]}-{x[2]} {x[3]} hp0 {x[4]:.0f} low {x[5]:.0f} {'DEAD' if x[7] else ''} k/s {x[9]:.0f} of {x[10]//1000}k up {x[6]} pressed {x[8]}")
