"""bellows in Bear Form without a Skull Bash: what happens in 3 s"""
import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
sp=mpc.Spells(); c,pulls=ours(sys.argv[1],[int(sys.argv[2])])
for k,t,m,o,run in pulls:
    g=next(x for x,y in m.items() if y=="Feral")
    E=[((tt-o)/1e3,ty,x,y,json.loads(p)) for tt,ty,x,y,p in c.execute("select t,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? and type in('taken','cast_verified','cast_unverified','cast','cast_refused','started','landed','posture') order by t,id",(run,g,o,o+t*1e3))]
    for i,e in enumerate(E):
        if e[1]=="taken" and e[4].get("spell") in(1234681,1235125) and e[4].get("kind")!="periodic":
            pre=[x for x in E if e[0]-2.2<x[0]<e[0] and x[1].startswith("cast_v") and x[4]["spell"]==5487]
            if not pre: continue
            post=[x for x in E if e[0]<=x[0]<e[0]+4]
            sk=[x for x in post if x[1].startswith("cast_") and x[4].get("spell") in(106839,"106839")]
            if sk and sk[0][1]!="cast_refused": continue
            s=next((x for x in post if x[1]=="started"),None); kd=round(((s[4]["to_x"]-s[4]["origin_x"])**2+(s[4]["to_y"]-s[4]["origin_y"])**2)**.5,1) if s else None
            print(k,round(e[0]),"land from boss",kd,"|"," ".join(f"{x[0]-e[0]:+.1f}{x[1][:9]}:{sp.name(int(x[4]['spell'])) if str(x[4].get('spell','')).isdigit() else str(x[4].get('spell',''))[:22]}{'/'+x[4]['gate'] if 'gate' in x[4] else ''}{'/'+x[4].get('result','') if x[1]=='cast_refused' else ''}{'/%.0f'%x[4]['distance'] if 'distance' in x[4] else ''}" for x in post if x[1] in("cast","cast_verified","cast_unverified","cast_refused"))[:420])
