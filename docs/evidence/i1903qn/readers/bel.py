import sys,json; sys.path.insert(0,'r'); import mj,collections as C,keys
R=json.load(open('ref.json')); a=237.3
W=["Blood","Holy","Arms","Elemental","Subtlety"]
DEF={55233:'VB',48792:'IBF',48707:'AMS',49028:'DRW',49039:'Lich',51052:'AMZ',498:'DivProt',642:'Bubble',633:'LoH',118038:'DbtS',97462:'Rally',108271:'Astral',198103:'EarthEle',31224:'Cloak',5277:'Evasion',1966:'Feint',185311:'Vial',6940:'Sac',1022:'BoP',31821:'AM',20594:'Stonef',432459:'Bulwark',432472:'SacredW',190456:'IgnoreP',23920:'Reflect',974:'EarthSh',114050:'Asc',1044:'Freedom',2094:'Blind',108281:'AG',108270:'StoneBW',192077:'WindRush',386208:'DefStance',202168:'ImpVic',34428:'VicRush',1856:'Vanish',462854:'Skyf'}
print("LOG")
cs=[(r[0]-a,r[1],DEF.get(r[2])) for r in R['casts'] if -3<r[0]-a<256 and r[2] in DEF]
print(" ".join(f"{t:.0f}:{w[:2]}:{n}" for t,w,n in cs))
def line(l,hit,casts):
    print(l," ".join(f"{w[:4]} {('%4.0fk %3.0f%%'%(hit[w][0]/1e3,hit[w][1])) if w in hit else '   -       '}" for w in W),"|",casts)
last=0
for r in R['taken']:
    t=r[0]-a
    if 0<t<256 and r[3] in(1234681,1235125) and t-last>20:
        last=t; hit={x[1]:(x[4]+x[5],100*(x[4]+x[5])/(x[7] or 1e6)) for x in R['taken'] if x[3]==r[3] and abs(x[0]-r[0])<.3}
        line(f"log +{t:.0f} {r[3]}",hit," ".join(f"{q-t:+.0f}{w[:2]}:{n}" for q,w,n in cs if t-9<q<t+.5))
lv=int(sys.argv[1]) if len(sys.argv)>1 else 24
tot=C.Counter(); n=C.Counter()
for s in ("qf","no","po"):
    for P in mj.load("h/"+s):
        if P['lv']!=lv: continue
        m=P['mem']; died=keys.build(P)['died']; up=[(x[0],x[1]) for x in P['ev'] if (x[2],x[3])==('death','revived')]
        cs=sorted({(round(x[0],1),m[x[1]],DEF[x[4]['spell']]) for x in P['ev'] if x[2]=='rotation' and x[3]=='cast_verified' and x[4].get('spell') in DEF and x[1] in m})
        for e in P['enc']:
            if e[0]!="The Hoardmonger": continue
            print(s,P['s'],e[3]); last=0
            for x in P['ev']:
                t=x[0]-e[1]
                if 0<t<e[2]-e[1] and (x[2],x[3])==('damage','taken') and x[4].get('spell') in (1234681,1235125) and x[4].get('kind')!='periodic' and x[0]-last>20:
                    last=x[0]; hit={}
                    for y in P['ev']:
                        if abs(y[0]-x[0])<.4 and (y[2],y[3])==('damage','taken') and y[4].get('spell')==x[4]['spell'] and y[4].get('kind')!='periodic':
                            d=y[4]; v=(d.get('health_removed') or 0)+(d.get('absorbed') or 0)+(d.get('overkill') or 0); hit[m[y[1]]]=(v,100*v/d['max_hp'])
                    dd=[m[g][:2] for q,g in died if -.3<q-x[0]<12]
                    line(f"  +{t:4.0f} {x[4]['spell']}",hit," ".join(f"{q-x[0]:+.0f}{w[:2]}:{k}" for q,w,k in cs if x[0]-9<q<x[0]+.5)+("  DIED "+",".join(dd) if dd else ""))
