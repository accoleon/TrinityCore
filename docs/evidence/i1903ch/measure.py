"""measure.py SET|PATH ...: the snow field's first gather per key and per set: seconds to the stand, party damage and living creatures per 10 s, until the gather is dead,
deaths, creatures that left the tank for a member, yards per 10 s. Two sets: how likely the difference is by chance (exact permutation of keys)."""
import sqlite3,sys,json,math,collections,itertools,statistics as st
J="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/"
def load(S):
    c=sqlite3.connect(f"file:{S if '/' in S else J+S+'.sqlite'}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; out=[]
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:(n[:4],r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g][1]][0]; ids=",".join(map(str,mem))
        t0=c.execute("select min(begin_ms) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry in(241809,241874,241872) and begin_y<-5540 and begin_x between 4240 and 4480",(run,i)).fetchone()[0]
        if not t0: print(S,"key",K,"no snow field gather"); continue
        d=dict(clock=(t0-s)/1000); ev=[((t-t0)/1000,json.loads(p)) for t,p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and subsystem='Group' and feature='pull' and type='chain'",(tk,t0-1000,t0+150000))]
        sd=[t for t,p in ev if p.get("result")=="stand"]; d["stand"]=sd[0] if sd else None
        cc=[((b-t0)/1000,(e-t0)/1000 if e else 999,by,u) for b,e,by,u in c.execute("select begin_ms,end_ms,end_by,unit from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?",(run,i,t0-15000,t0+150000))]
        G=[x for x in cc if x[0]<=(sd[0] if sd else 30)+8]; d["pack"]=len(G); d["dead"]=max(x[1] for x in G) if G else None; d["dead80"]=sorted(x[1] for x in G)[int(len(G)*.8)-1]
        end=min(d["dead"],150); d["alive"]=[sum(b<=t<e for b,e,_,_ in G) for t in range(0,80,10)]
        dm=[((t-t0)/1000,a) for t,a in c.execute(f"select t,amount from damage_done where run_id=? and guid in({ids}) and t between ? and ?",(run,t0,t0+150000))]
        d["dmg"]=[sum(a for t,a in dm if x<=t<x+10)/1e7 for x in range(0,80,10)]; d["dmg60"]=sum(a for t,a in dm if t<60)/6e7
        P=collections.defaultdict(dict)
        for t,g,x,y,hp in c.execute("select t,guid,x/100.0,y/100.0,hp from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,i,t0-25000,t0+155000)): P[(t-t0)//1000][g]=(x,y,hp)
        d["deaths"]=sum(1 for g in mem for a,b in itertools.pairwise(sorted(P)) if a<=end and g in P[a] and g in P[b] and P[a][g][2]>0 and P[b][g][2]<=0)
        d["yd"]={}; far=n=0
        for x in range(-20,80,10): d["yd"][x]=[math.dist(P[x][g][:2],P[x][tk][:2]) for g in mem if g!=tk and x in P and g in P[x] and tk in P[x] and P[x][g][2]>0]
        for q in range(0,40):
            for g in mem:
                if g!=tk and g in P[q] and tk in P[q] and P[q][g][2]>0: n+=1; far+=math.dist(P[q][g][:2],P[q][tk][:2])>35
        d["far35"]=far/max(1,n); a=[v for q in range(0,40) for g in mem if g!=tk and g in P[q] and tk in P[q] and P[q][g][2]>0 for v in[math.dist(P[q][g][:2],P[q][tk][:2])]]; d["ydmed"]=st.median(a)
        # a creature whose sampled target is a member after it was the tank, while the tank lives
        col=[r[1] for r in c.execute("pragma table_info(creature_sample)")]; left=set(); tgt={}; pl={a:b for a,b in c.execute("select id,low from unit where guid like 'Player%'")}
        for t,u,g in c.execute("select t,unit,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,i,t0,t0+int(end*1000))):
            g=pl.get(g)
            if tgt.get(u)==tk and g in mem and g!=tk and P[(t-t0)//1000].get(tk,(0,0,0))[2]>0: left.add(u)
            if g: tgt[u]=g
        d["left"]=len(left); d["hits"]=c.execute(f"select count(*) from damage_taken where run_id=? and guid in({ids}) and guid<>? and kind='melee' and t between ? and ?",(run,tk,t0,t0+40000)).fetchone()[0]
        out.append(d)
    return out
def chance(a,b):
    a=[x for x in a if x is not None]; b=[x for x in b if x is not None]
    if not a or not b: return float("nan")
    al=a+b; o=abs(st.mean(a)-st.mean(b)); n=h=0
    for c in itertools.combinations(range(len(al)),len(a)):
        x=[al[i] for i in c]; r=(sum(al)-sum(x))/len(b); n+=1; h+=abs(sum(x)/len(a)-r)>=o-1e-9
    return h/n
if __name__=="__main__":
    R={}
    for S in sys.argv[1:]:
        R[S]=load(S); print("==",S)
        for k,d in enumerate(R[S],1): print(k,f"clock {d['clock']:.0f} stand {d['stand'] and round(d['stand'])} pack {d['pack']} dead80 {d['dead80']:.0f} dead {d['dead']:.0f} deaths {d['deaths']} left {d['left']} hits on members {d['hits']} median yd {d['ydmed']:.0f} over 35 yd {d['far35']:.2f} dmg60 {d['dmg60']:.2f} M/s")
        print("yards 10/50/90 %:"," | ".join(f"{x:+d}s {'/'.join(f'{sorted(v)[int(len(v)*p)]:.0f}' for p in(.1,.5,.9))}" for x in range(-20,80,10) for v in[[y for d in R[S] for y in d['yd'][x]]] if v))
        print("damage M/s per 10 s:"," ".join(f"{st.mean(d['dmg'][j] for d in R[S]):.2f}" for j in range(8)),"| alive:"," ".join(f"{st.mean(d['alive'][j] for d in R[S]):.1f}" for j in range(8)))
    if len(R)>1:
        a,*o=R
        for b in o:
            print(f"-- {b} against {a}: mean, mean, chance")
            for k in("ydmed","far35","stand","dmg60","dead80","dead","deaths","left","hits","pack"):
                A=[d[k] for d in R[a]]; B=[d[k] for d in R[b]]; f=lambda v:st.mean([x for x in v if x is not None]); print(f"{k:8s} {f(A):8.2f} {f(B):8.2f}  {chance(A,B):.3f}")
