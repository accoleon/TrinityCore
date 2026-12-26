"""cnt.py ARCHIVE label lo hi: the puller's Group rows, equal ones (feature.type+result/why/reason) joined with their first and last second"""
import sys
lab=sys.argv.pop(2); lo=float(sys.argv.pop(2)); hi=float(sys.argv.pop(2))
from common import *
for k,(l,run,inst,start,end) in KEYS.items():
    if l!=lab: continue
    D={}
    for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({','.join(map(str,guids(k)))}) and feature in ('pull','gate','hold','way','carry','controller') and type not in ('stand_pack','order','leftover') order by t",(run,start+lo*1000,start+hi*1000)):
        d=json.loads(p); key=(f+'.'+ty,d.get('result'),d.get('why') or d.get('reason') or d.get('what'),d.get('state'))
        e=D.setdefault(key,[sec(k,t),0,0,p]); e[1]=sec(k,t); e[2]+=1; e[3]=p
    for key,e in D.items(): print(f"{e[0]:.0f}-{e[1]:.0f} x{e[2]} {' '.join(str(x) for x in key if x)} | {re.sub(r'[{}]|.(boss|group|party|instance_id|map).:[^,]*,','',e[3])[:230]}")
