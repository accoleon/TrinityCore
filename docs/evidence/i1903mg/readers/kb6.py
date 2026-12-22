"""kb6.py: for each throw of a melee dealer: which movement ability came, else why not"""
import sys;sys.argv=['x']
exec(open('kb4.py').read().split("seen=set()")[0].split("back=C.default")[0]); 
exec("back=C.defaultdict(list)"); 
src=open('kb4.py').read(); src=src[src.index("ev=C.defaultdict"):src.index("seen=set()")]; exec(src)
out=C.Counter(); ex=[]
for x in o:
    if x['sec']!='The Hoardmonger' or x['spec'] in('Subtlety','Elemental'): continue
    for t0 in ev.get((x['run'],pn.get((x['run'],x['party']))),[]):
        t=(t0-x['t0'])/1000
        if not x['lo']<=t<=x['hi']-8: continue
        a=[(round(u-t,1),json.loads(p)) for u,k,p,_,_ in x['ev'] if k=='encounter.move_ability' and t-1<=u<=t+6]
        w=[json.loads(p) for u,k,p,_,_ in x['ev'] if k=='encounter.walk' and t<=u<=t+14][:1]
        lc=[round(t-u) for u,k,p,_,_ in x['ev'] if k=='encounter.move_ability' and u<t-1 and json.loads(p)['result']=='ok'][-2:]
        hz=[(round(u-t,1),json.loads(p).get('spell')) for u,k,p,_,_ in x['ev'] if k in('avoid.hazard',) and t<=u<=t+6 and json.loads(p)['what']!='clear']
        s=[(q,d['name'],d['result']) for q,d in a]
        ow=[(round(u-t,1),json.loads(p)['owner']) for u,k,p,_,_ in x['ev'] if k=='owner.claim' and t<=u<=t+6]
        out[x['spec'],s[0][1:] if s else None]+=1
        ex.append((x['spec'],s,'since last',lc,'walk',[(d['why'],round(d['walk_yd']),d['ready_unused'],d['unused_why'][:120],d['used']) for d in w],'haz',hz,ow))
print(out)
for e in ex[::4][:30]: print(e)
