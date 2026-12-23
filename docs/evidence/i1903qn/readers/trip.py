# every member's throw set: hits per set, lowest health, own damage share, died; by set count
import sys; sys.path.insert(0,'r'); import mj,collections as C,json
T=C.defaultdict(list)
lv=int(sys.argv[1])
for s in ("qf","no","po"):
    for P in mj.load("h/"+s):
        if P['lv']!=lv: continue
        m=P['mem']
        for e in P['enc']:
            if e[0]!="The Hoardmonger": continue
            by=C.defaultdict(list)
            for x in P['ev']:
                if e[1]<=x[0]<=e[2] and (x[2],x[3])==('damage','taken') and x[4].get('spell')==1234734: by[int((x[0]-e[1]-20)//40.1),x[1]].append(x)
            for (k,g),v in by.items():
                d=[(100*((x[4].get('health_removed')or 0)+(x[4].get('absorbed')or 0)+(x[4].get('overkill') or 0))/x[4]['max_hp'],100*x[4]['hp']/x[4]['max_hp']) for x in v]
                dead=any(x[4].get('killed') for x in v)
                T[m[g],len(v)].append((min(h for _,h in d),sum(q for q,_ in d)/len(d),dead,s,P['s'],round(v[-1][0]-e[1])))
for k,v in sorted(T.items()): print(k,"n",len(v),"median lowest %.0f"%sorted(x[0] for x in v)[len(v)//2],"under 20%%: %d"%sum(x[0]<20 for x in v),"mean hit %.0f"%(sum(x[1] for x in v)/len(v)),"killed",sum(x[2] for x in v),[x[3:] for x in v if x[2]])
