"""Every death of the section: second, member, killer, and of its own defensives and the party's externals which stood ready, which ran and the
seconds left of the others. ready.py DB"""
import sys;from sides import *
from names import sn
for S in keys(sys.argv[1]):
    hi=S['dead_sentinel'] if S.get('dead_sentinel') else S['to']
    for t,g,f,ty,p in S['ev']:
        if (f,ty)!=('death','died') or not S['from']<=t<=hi: continue
        r=p.get('ready') or {};say=lambda x,s:f"{sn(x)}"
        own=[(sn(a),b,c) for a,b,c in r.get('own',[])];ext=[(S['members'].get(c,('?',))[0],sn(a),b) for c,a,b in r.get('externals',[])]
        print(f"{S['label']} {S['route'][4:]} {t:7.1f} {S['members'][g][0]:15} spec {S['members'][g][1]} by {p.get('killer_name')} | ready: {', '.join([a for a,b,c in own if not b]+[f'{n} of {w}' for w,n,b in ext if not b]) or 'none'} | runs: {', '.join(f'{a} {c/1000:.0f} s' for a,b,c in own if c) or 'none'} | recovers: {', '.join([f'{a} {b/1000:.0f} s' for a,b,c in own if b]+[f'{n} of {w} {b/1000:.0f} s' for w,n,b in ext if b])}")
