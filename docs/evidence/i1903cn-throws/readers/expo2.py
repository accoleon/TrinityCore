import sys; sys.path.insert(0,'/tmp/i1903cn')
from ana import *
SH={108271:8,403876:8,498:8,642:8,118038:8,31224:5,1966:6,5277:10,1022:10,6940:12,23920:5,198103:0}
def standing(q,run,g,t):
    out=[]
    for sp in SH:
        r=q.execute("select t,what from member_aura where run_id=? and guid=? and spell=? and t<=? and t>? order by t desc,id desc limit 1",(run,g,sp,t,t-12000)).fetchone()
        if r and r[1]!=2: out.append(sp)
    return out
def run_(dbs,RUN=4):
    size=collections.defaultdict(list); rows=[]; ch=0; ab=collections.defaultdict(lambda:[0,0]); hits=collections.Counter(); low=collections.defaultdict(list); deaths=0
    for db,log in dbs:
        for c in channels(db,RUN,log):
            q,run,t0=c['q'],c['run'],c['t0']; ch+=1
            for g,n in c['mem'].items():
                if n=='Kedr' or not hp_at(q,run,g,t0+1000): continue
                D=q.execute("select t,damage,absorbed,hp,max_hp,killed from damage_taken where run_id=? and guid=? and spell=? and t between ? and ? and damage+absorbed>0 order by t",(run,g,SP,t0+1000,t0+9000)).fetchall()
                for t,d,a,h,mh,k in D:
                    if not standing(q,run,g,t): size[n].append(100*(d+a)/mh)
                    ab[n][0]+=a; ab[n][1]+=a+d; deaths+=bool(k)
                hits[len(D)]+=1
                if D: low[len(D)].append(min(100*(x[3] or 0)/x[4] for x in D))
                rows.append((c,g,n,D))
    big={n:st.quantiles(v,n=10)[-1] for n,v in size.items()}
    print("channels",ch,"| member-channels by throws",dict(sorted(hits.items())),"| median lowest health %",{k:round(st.median(v)) for k,v in sorted(low.items())},"| killed",deaths,"| absorbed %",{n:round(100*a/b) for n,(a,b) in ab.items()})
    print("size without a defensive p10/median/p90",{n:tuple(round(st.quantiles(v,n=10)[k]) for k in(0,4,8)) for n,v in size.items()})
    ex=[]
    for c,g,n,D in rows:
        q,run,t0,s=c['q'],c['run'],c['t0'],c['s']; best=None
        for v,rel in ((1,1100),(2,3300),(3,5500)):
            hit=[x for x in D if 0<=x[0]-(t0+rel)<2100]
            for t in (t0+rel,(hit[0][0]-30) if hit else t0+rel+800):
                h=hp_at(q,run,g,t)
                if not h or h>=big[n]: continue
                e=dict(db=c['db'][-11:-7],kid=c['kid'],n=n,at=round((t-s)/1000),v=v,h=round(h),pot=pot(q,run,g,s,t)[:2],ready=ready(q,run,g,t),stand=standing(q,run,g,t),hit=len(hit),killed=any(x[5] for x in hit),c=c,g=g,t=t,atrel=t==t0+rel)
                e['pot']=(e['pot'][0],e['pot'][1])
                ex.append(e); break
    return ex,big,ch
def summ(ex,ch):
    print(f"exposed (member, volley): {len(ex)} in {ch} channels = {len(ex)/ch:.2f} a channel; with no defensive standing and something ready {sum(1 for e in ex if not e['stand'] and (e['ready'] or e['pot'][0]))}")
    for n in sorted({e['n'] for e in ex}):
        X=[e for e in ex if e['n']==n]
        print(" ",n,len(X),"standing",sum(bool(e['stand']) for e in X),"| potion ready",sum(e['pot'][0] for e in X),"own ready",sum(bool(e['ready']) for e in X),"either",sum(bool(e['ready'] or e['pot'][0]) for e in X),"| hit",sum(e['hit']>0 for e in X),"killed",sum(e['killed'] for e in X),collections.Counter(tuple(e['ready']) for e in X).most_common(5))
if __name__=="__main__":
    ex,big,ch=run_([(f"/tmp/i1903cn/lq{n}.sqlite",f"/tmp/i1903cn/sup{n}.txt") for n in (15,16,17,18)])
    summ(ex,ch); pickle.dump([{k:v for k,v in e.items() if k!='c'} for e in ex],open('ex.pkl','wb'))
    for e in ex:
        if e['killed'] : print({k:v for k,v in e.items() if k not in('c','g','t')})
