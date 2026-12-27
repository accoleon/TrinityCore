"""check.py ARCHIVE[:NAMES]...: from the first pull to the second gather's end: its length, deaths, falls below 25 % for 1 s or more, party damage a second, defensive uses by spec, damage a use takes the edge off (landed in its 8 s), and overlaps per key. The first archive is the new build; p by permutation of keys (20000)."""
import sys,sqlite3,json,random
from statistics import median,mean
from collections import defaultdict
DF={262:{108271:'AstralShift'},65:{498:'DivineProtection',642:'DivineShield',6940:'BlessingOfSacrifice',633:'LayOnHands'},71:{118038:'DieByTheSword',97463:'RallyingCry'},261:{5277:'Evasion',31224:'Cloak',1966:'Feint'},250:{55233:'VampiricBlood',48792:'IceboundFortitude',48707:'AntiMagicShell'}}
def read(a):
    f,_,pre=a.partition(':'); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); K=[]
    for k,run,inst,st in c.execute('select id,run_id,instance_id,started_ms from keystone_run').fetchall():
        m={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; lab=list(m.values())[0][0][-2:]
        if pre and lab[0] not in pre: continue
        ev=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where instance_id=? and feature='pull' and type='pull' and t between ? and ? order by t",(inst,st-5000,st+400000))]
        b=next((t for t,d in ev if d.get('result')=='pulling'),None); e=next((t for t,d in ev if d.get('result')=='cleared' and (d.get('pull_n') or 0)>=2),None)
        if not b: continue
        hi=e or st+260000; G=','.join(map(str,m)); x=dict(l=lab,sec=(e-b)/1000 if e else None,end=(hi-st)/1000,fall=0,dead=[],use=defaultdict(int),worth=[])
        for t,g,s in c.execute(f"select t,guid,spell from damage_taken where killed=1 and guid in ({G}) and t between ? and ?",(st,hi)): x['dead'].append((round((t-st)/1000,1),m[g][0],s))
        x['dps']=(c.execute(f"select sum(amount) from damage_done where guid in ({G}) and t between ? and ?",(b,hi)).fetchone()[0] or 0)/((hi-b)/1000)/1e6 if 'amount' in [r[1] for r in c.execute('pragma table_info(damage_done)')] else 0
        for g,(n,s) in m.items():
            P=sorted([(t,100*h/x_) for t,h,x_ in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ?',(g,b,hi)) if x_]+[(t,100*h/x_) for t,h,x_ in c.execute('select t,hp,max_hp from damage_taken where guid=? and t between ? and ? and hp is not null',(g,b,hi)) if x_])
            lo=None
            for t,p in P+[(hi,100)]:
                if p<25 and lo is None: lo=t
                if p>=25 and lo is not None:
                    if t-lo>=1000 and s!=250: x['fall']+=1
                    lo=None
            for sp,nm in DF[s].items():
                tt=[t for t, in c.execute('select t from member_aura where guid=? and spell=? and what=0 and t between ? and ?',(g,sp,b,hi))] if sp not in (6940,633) else []
                x['use'][nm]+=len(tt)
                if s!=250 and sp not in (6940,1966):
                    for t in tt:
                        q=c.execute('select sum(coalesce(damage,0)+coalesce(absorbed,0)),max(max_hp) from damage_taken where guid=? and t between ? and ?',(g,t,t+8000)).fetchone(); x['worth'].append(100*(q[0] or 0)/(q[1] or 1e9))
            if s==65: x['use']['BlessingOfSacrifice']=sum(1 for o in m if o!=g for _ in c.execute('select 1 from member_aura where guid=? and spell=6940 and what=0 and t between ? and ?',(o,b,hi)))
        K.append(x)
    return K
def perm(A,B,f):
    if not A or not B: return 1
    o=abs(f(A)-f(B)); P=A+B; r=random.Random(1); n=0
    for _ in range(20000): r.shuffle(P); n+=abs(f(P[:len(A)])-f(P[len(A):]))>=o-1e-12
    return n/20000
S=[(a.split('/')[-1],read(a)) for a in sys.argv[1:]]
for n,K in S:
    w=[v for x in K for v in x['worth']]; L=[x['sec'] for x in K if x['sec']]
    print(f"{n}: keys {len(K)} cleared {len(L)} median {median(L):.1f} s | deaths {sum(len(x['dead']) for x in K)} in {sum(bool(x['dead']) for x in K)} keys | falls under 25 % for 1 s {sum(x['fall'] for x in K)} ({mean(x['fall'] for x in K):.2f} a key) | party damage {median(x['dps'] for x in K):.2f} M/s | landed on a defensive's 8 s: median {median(w):.0f} mean {mean(w):.0f} %, under 25 %: {sum(v<25 for v in w)} of {len(w)}")
    print('   uses a key',{u:round(mean(x['use'][u] for x in K),2) for u in sorted({u for x in K for u in x['use']})})
    print('   deaths',[d for x in K for d in x['dead']])
N=S[0][1]
for n,K in S[1:]:
    print('p against',n,{'length':perm([x['sec'] for x in N if x['sec']],[x['sec'] for x in K if x['sec']],median),'damage':perm([x['dps'] for x in N],[x['dps'] for x in K],median),'falls':perm([x['fall'] for x in N],[x['fall'] for x in K],mean),'landed on a use':perm([v for x in N for v in x['worth']],[v for x in K for v in x['worth']],mean)})
