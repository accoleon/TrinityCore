"""per +20 key with the carry: the gather of the carried pack (chain with result gather/carry), Beasttamer distance at the stand, seconds from the stand to Nalorakk's pull; and what the no set did with the pack"""
import sys,json
sys.path.insert(0,'r')
import mj
from walks import setup
for d in("new/p","no/p"):
  for P in mj.load(d):
    if P["lv"]!=20: continue
    o,m,tk,D=setup(P); ev=P["ev"]
    if not m[4]: continue
    out=[]
    for e in ev:
        z=e[4]
        if e[1]==tk and e[2]=="pull" and m[4]<e[0]<(m[5] or 2600):
            if e[3]=="carry" and z.get("result") in("woken","gather","fits","refused","no_way_round"): out.append((round(e[0]),z["result"],z.get("name") or z.get("creatures"),z.get("spawn_id")))
            if e[3]=="chain" and z.get("result")=="goes_on" and z.get("far_entry")==245145: out.append((round(e[0]),"stand: far",round(z["far_yd"]),"near",z["near"],"to Nalorakk",m[5] and round(m[5]-e[0])))
    k={}
    for e in ev:
        if e[2]=="damage" and e[3]=="done" and e[4].get("target_entry")==245145 and e[4].get("killed") and e[0]>m[4]: k[e[4]["target_guid"][-8:]]=(round(e[0]),round(e[5] or 0))
    print(d,P["s"],round(m[4]),m[5],out[:12],"beasttamer kills (s, killer x)",sorted(k.values()))
