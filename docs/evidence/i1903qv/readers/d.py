"""d.py KEY FROM TO [feat[.type],...] [-m member] [-w width] [-x feat.type,...]"""
import sys,pickle,json,argparse
a=argparse.ArgumentParser();a.add_argument('k');a.add_argument('a',type=float);a.add_argument('b',type=float);a.add_argument('f',nargs='?',default='');a.add_argument('-m');a.add_argument('-x',default='');a.add_argument('-w',type=int,default=400);a.add_argument('-c',action='store_true');a.add_argument('-d',default='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p');a.add_argument('-g');o=a.parse_args()
P=pickle.load(open(f'{o.d}/{o.k}.pkl','rb'));import collections as C
F=[x for x in o.f.split(',') if x];X=[x for x in o.x.split(',') if x];n=C.Counter()
hit=lambda L,e:any(x==e[2] or x==e[2]+'.'+e[3] for x in L)
for e in P['ev']:
    if not o.a<=e[0]<=o.b: continue
    if F and not hit(F,e) or X and hit(X,e): continue
    m=P['mem'].get(e[1],'-')
    if o.m and not m.startswith(o.m): continue
    if o.c: n[e[2]+'.'+e[3]]+=1;continue
    d=dict(e[4]);[d.pop(z,None) for z in ('instance_id','party','spec')]
    s=json.dumps(d,separators=(',',':')).replace('"','')
    if o.g:
        import re
        if not re.search(o.g,s+' '+e[2]+'.'+e[3]): continue
    print(f"{e[0]:.1f} {m[:4]} {e[2]}.{e[3]} {s[:o.w]}"+(f" @{e[5]:.0f},{e[6]:.0f}" if e[5] is not None else ''))
if o.c:
    for k,v in n.most_common(): print(v,k)
