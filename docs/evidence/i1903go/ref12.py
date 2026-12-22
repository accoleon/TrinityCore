exec(open("/tmp/i1903go/w/ref479.py").read().split("for rid,a,b in")[0])
r=mpc.resolve_ref("26582959",C); pl=r.players()
import collections
print([m for m in dir(r) if not m.startswith('__')])
hit=collections.OrderedDict()
for e in sorted(r.events("DamageDone","Friendlies",0,275,check=False),key=lambda e:e["timestamp"]):
    k=(e.get("targetID"),e.get("targetInstance",0)); t=r.fs(e["timestamp"]); 
    if k[0] in pl: continue
    h=hit.setdefault(k,[t,t,set()]); h[1]=t; h[2].add(e.get("sourceID"))
for k,h in hit.items():
    if h[1]>195: print(k, r.enemy_name(k[0]) if hasattr(r,'enemy_name') else '', round(h[0],1),round(h[1],1), len(h[2]))
