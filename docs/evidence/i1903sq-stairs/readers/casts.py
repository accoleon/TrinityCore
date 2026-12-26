"""casts.py PKL FROM TO [member]: every cast of the members between two seconds of the stretch."""
import pickle,sys
d=pickle.load(open(sys.argv[1],'rb')); a=d['a']; lo,hi=float(sys.argv[2])+a,float(sys.argv[3])+a; who=sys.argv[4] if len(sys.argv)>4 else None
if d['side']=='log': R=[(t,m,n,i,tg) for t,ty,m,n,i,tg,me in d['casts'] if ty=='cast' and isinstance(m,str) and me]
else:
    import json,os
    N=json.load(open('/tmp/sq/names.json')) if os.path.exists('/tmp/sq/names.json') else {}
    R=[(t,m,N.get(str(p.get('spell')),p.get('spell_name') or p.get('spell')),p.get('spell'),p.get('target')) for t,m,f,y,p in d['rows'] if f=='rotation' and y in('cast_verified',)]
by={}
for t,m,n,i,tg in R:
    if lo<=t<=hi and (not who or m.startswith(who)): by.setdefault(m,[]).append(f"{t-a:.1f} {n}"+(f">{str(tg)[:5]}" if d['side']=='log' and tg and tg in d['pos'] else ''))
for m,v in by.items(): print(f"{m}: "+' | '.join(v))
