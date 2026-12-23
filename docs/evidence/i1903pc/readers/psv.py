"""every 1247030 hit and every volley in the pickles: per member, distance to its nearest spot over time"""
import sys,pickle,math,re,collections as C
sys.dont_write_bytecode=True
import mj
R="/home/accoleon/wowmidnight-runtime/evidence/i1903pc"
S=pickle.load(open(R+"/snap.pkl","rb"))
V=0;H=0;late=[]
det=len(sys.argv)>1
for s in ("no","nb","mj"):
    for P in mj.load(f"{R}/pk/{s}"):
        mem=P["mem"]; ev=P["ev"]
        for t,d in S[s]:
            if d["instance"]!=P["ins"] or d["trigger_spell_id"]!=1246986: continue
            T=(t-P["t0"])/1000; V+=1
            pts=[tuple(map(float,m)) for m in re.findall(r"\((-?[\d.]+),(-?[\d.]+)\)",d["players"])]
            hits=[e for e in ev if e[2]=="damage" and e[3]=="taken" and e[4]["spell"]==1247030 and T<e[0]<T+4]
            by=C.Counter(e[1] for e in hits); H+=len(hits)
            if not hits: continue
            print(f"\n{s} {P['s']} +{P['lv']} volley {T:.2f} elapsed {d['cast_elapsed_ms']} spots {len(pts)} hits",{mem[g]:n for g,n in by.items()},"at",[round(e[0]-T,2) for e in hits], [round(100*e[4]['damage']/e[4]['max_hp']) for e in hits])
            if det:
                for g in by:
                    print("  --",mem[g])
                    lastp=None
                    for e in ev:
                        if e[1]==g and T-0.6<=e[0]<=T+3.2:
                            x,y=e[5],e[6]; dist=min(math.dist((x,y),p) for p in pts) if x is not None else -1
                            keep=e[2] in("avoid","steer","spacing","move","rotation","charge") or e[3] in("order",)
                            if keep or (lastp and math.dist(lastp,(x,y))>0.7) or (e[2]=="damage" and e[3]=="taken" and e[4]["spell"]==1247030):
                                q={k:v for k,v in e[4].items() if k in("what","why","spell","spell_id","trigger_spell_id","purpose","result","kind","state","late","path_yd","spot_x","spot_y","refusal","reason","rejects","who","hazard_x","hazard_y","chosen","move_x","move_y","left_ms","rooted","edge_yd","goal","x","y","to_x","to_y","path_result")}
                                print(f"    {e[0]-T:5.2f} ({x:.1f},{y:.1f}) d={dist:4.1f} {e[2]}.{e[3]} {q}"); lastp=(x,y)
print("volleys",V,"hits",H)
