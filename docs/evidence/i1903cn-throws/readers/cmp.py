import sys; sys.path.insert(0,'/tmp/i1903cn')
import importlib.util,importlib.machinery
from ana import *
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
H=collections.defaultdict(list); AB=collections.defaultdict(lambda:[0,0]); SZ=collections.defaultdict(list); lowc=collections.defaultdict(list); who=collections.Counter(); ch=0; own=collections.Counter()
nx=collections.defaultdict(list)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,ab=r.master()
    nm=lambda i:p[i]["spec"]
    D=sorted([(r.fs(e["timestamp"]),e["targetID"],e.get("amount",0),e.get("absorbed",0),e.get("hitPoints",0),e.get("maxHitPoints",1)) for e in r.events("DamageTaken",check=False) if e.get("abilityGameID")==SP and e.get("targetID") in p and e["type"]=="damage" and (e.get("amount",0)+e.get("absorbed",0))>0],key=lambda x:x[0])
    heal=[(r.fs(e["timestamp"]),e["targetID"],e.get("amount",0),e.get("sourceID"),ab.get(e["abilityGameID"])) for e in r.events("Healing",check=False) if e.get("targetID") in p and e["type"]=="heal"]
    st0=[t for k,(t,*_) in enumerate(D) if not k or t-D[k-1][0]>15]; ch+=len(st0)
    for a in st0:
        for g in p:
            X=[x for x in D if x[1]==g and a<=x[0]<a+9]
            if not X or p[g].get("role")=="tank" or "Blood" in nm(g) or "Brew" in nm(g): continue
            mh=max(x[5] for x in X); 
            if mh<1000: print("no maxhp",rid); break
            lowc[len(X)].append(100*min(x[4] for x in X)/mh)
            for x in X:
                SZ[nm(g)].append(100*(x[2]+x[3])/mh); AB[nm(g)][0]+=x[3]; AB[nm(g)][1]+=x[2]+x[3]
                if x[0]<a+4.0:
                    h=[y for y in heal if y[1]==g and x[0]-.02<=y[0]<x[0]+2.2]
                    H[nm(g)].append(100*sum(y[2] for y in h)/mh); 
                    for y in h: who[(p[y[3]]["spec"] if y[3] in p else "?",y[4])]+=100*y[2]/mh
                    later=[y for y in X if y[0]>x[0]+.3]
                    if later: nx[nm(g)].append(100*(later[0][4]+later[0][2])/mh)
print("LOGS channels",ch,"lowest median by throws",{k:(len(v),round(st.median(v)),round(min(v))) for k,v in sorted(lowc.items())})
for n in SZ: print(" ",n,len(SZ[n]),"size",[round(x) for x in st.quantiles(SZ[n],n=10)[::4]],"absorbed %d%%"%(100*AB[n][0]/AB[n][1]),"healed in 2.2 s after an early throw: mean %.0f median %.0f n %d"%(st.mean(H[n] or [0]),st.median(H[n] or [0]),len(H[n])),"health before next throw",(round(st.median(nx[n])),len(nx[n])) if nx[n] else None)
print({k:round(v) for k,v in who.most_common(16)})
print("OURS")
H.clear();nx.clear();who.clear(); 
for n0 in (15,16,17,18):
    for c in channels(f"/tmp/i1903cn/lq{n0}.sqlite",4,f"/tmp/i1903cn/sup{n0}.txt"):
        q,run,t0=c['q'],c['run'],c['t0']; un={u:nn for u,nn in c['units'].items()}
        for g,n in c['mem'].items():
            if n=="Kedr": continue
            X=q.execute("select t,damage,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and spell=? and t between ? and ? and damage+absorbed>0 order by t",(run,g,SP,t0+1000,t0+9000)).fetchall()
            for x in X:
                if x[0]<t0+1100+1500+2200:
                    h=q.execute("select h.effective,h.guid,h.spell from heal_done h join unit u on u.id=h.target where h.run_id=? and h.instance_id=? and h.t>=? and h.t<? and u.name=(select name from keystone_member where guid=? limit 1)",(run,c['inst'],x[0]-20,x[0]+2200,g)).fetchall()
                    H[n].append(100*sum(y[0] or 0 for y in h)/x[4])
                    for y in h: who[(c['mem'].get(y[1]),y[2])]+=100*(y[0] or 0)/x[4]
                    later=[y for y in X if y[0]>x[0]+300]
                    if later: nx[n].append(100*(later[0][3]+later[0][1])/x[4])
for n in H: print(" ",n,"healed mean %.0f median %.0f n %d"%(st.mean(H[n]),st.median(H[n]),len(H[n])),"health before next",(round(st.median(nx[n])),len(nx[n])))
print({k:round(v) for k,v in who.most_common(16)})
