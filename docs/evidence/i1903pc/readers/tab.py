"""tab.py PICKLEROOT: every member death outside the bosses."""
import sys, json, collections as C, bisect
sys.dont_write_bytecode=True
import mj
CDS={"Blood":{55233:90,48792:120,48707:60,49039:120},"Holy":{498:60,642:210},"Arms":{118038:120,97462:180},"ArmsOld":{118038:120,97462:180},"Elemental":{108271:120},"Restoration":{108271:120},"Subtlety":{31224:120,5277:120,1966:15,185311:30},"Outlaw":{31224:120,5277:120,1966:15},"Feral":{22812:60,61336:180},"Brewmaster":{115203:180}}
N={55233:"VampBlood",48792:"Icebound",48707:"AMS",49039:"Lichborne",498:"DivProt",642:"DivShield",118038:"DieBySword",97462:"Rallying",108271:"AstralShift",31224:"Cloak",5277:"Evasion",1966:"Feint",185311:"CrimsonVial",22812:"Barkskin",61336:"SurvInst",115203:"FortBrew",20594:"Stoneform",6940:"BlessSac",1022:"BlessProt",633:"LayOnHands",31821:"AuraMastery",98008:"SpiritLink"}
EXT={"Holy":{6940:120,1022:300,633:420,31821:180},"Restoration":{98008:180}}
def load(root):
    for s in ("no","nb","mj"):
        for P in mj.load(f"{root}/{s}"): P["set"]=s; yield P
def deaths(P):
    ev=P["ev"]; mem=P["mem"]; end=next((e[0] for e in ev if e[2]=="run" and e[3]=="keystone_complete"),2500)
    use=C.defaultdict(list)
    for e in ev:
        if e[2]=="rotation" and e[3] in("cast_verified","cast_unverified","external_cast","defensive_order","after_tank_cast") and e[4].get("spell"): use[e[1],int(e[4]["spell"])].append(e[0])
    out=[]; alive={}
    for i,e in enumerate(ev):
        if e[2]=="death" and e[3]=="died" and e[1] in mem and e[0]<=end+1:
            t,g=e[0],e[1]
            if any(a<=t<=(b or 1e9)+3 for _,a,b,*_ in P["enc"]): continue
            hits=[x for x in ev if x[1]==g and x[2]=="damage" and x[3]=="taken" and t-6<=x[0]<=t+.1]
            k=next((x for x in reversed(hits) if x[4].get("killed")),hits[-1] if hits else None)
            out.append((t,g,k,hits,use))
    return out
if __name__=="__main__":
    rows=[]
    for P in load(sys.argv[1]):
        last=None; heal=next(g for g in P["mem"] if mj.role(P["mem"][g])=="healer")
        for t,g,k,hits,use in deaths(P):
            d=k[4] if k else {}
            m=d.get("max_hp") or 1; before=(d.get("hp",0)+d.get("health_removed",0))/m*100
            raw=(d.get("damage",0)+0)/m*100
            spec=P["mem"][g]
            rdy=[N[s] for s,cd in {**CDS.get(spec,{}),20594:120}.items() if not any(t-cd<u<=t for u in use[g,s])]
            ex=[N[s] for s,cd in EXT[P["mem"][heal]].items() if g!=heal and not any(t-cd<u<=t for u in use[heal,s])]
            loss=C.Counter()
            for h in hits:
                if h[0]>=t-3: loss[(h[4].get("source"),h[4].get("spell"),h[4].get("spell_name"))]+=(h[4].get("health_removed") or 0)/m*100
            first=last is None or t-last>30; last=t
            rows.append(dict(set=P["set"],key=P["s"],lv=P["lv"],t=round(t,2),g=g,who=spec,src=d.get("source"),spell=d.get("spell"),name=d.get("spell_name"),share=round(raw),absd=round(d.get("absorbed",0)/m*100),before=round(before),first=first,ready=rdy,ext=ex,loss=[(a[0],a[1],round(v)) for a,v in loss.most_common(4)]))
    json.dump(rows,open("rows.json","w"))
    for r in rows: print(r["set"],r["key"],r["lv"],r["t"],r["who"],"FIRST" if r["first"] else "",r["src"],r["spell"],f"share {r['share']} abs {r['absd']} before {r['before']}","ready",",".join(r["ready"]),"ext",",".join(r["ext"]),r["loss"])
    c=C.Counter(); f=C.Counter()
    for r in rows:
        if r["share"]>50: c[r["src"],r["spell"]]+=1; f[r["src"],r["spell"]]+=r["first"]
    print(len(rows),sum(c.values())); [print(v,f[k],k) for k,v in c.most_common()]
