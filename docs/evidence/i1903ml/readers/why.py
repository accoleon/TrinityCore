"""why.py WORKDIR [SPECS] : idle seconds per 100 s of our members at each boss by what the member did (i1903mg's cause.py labels), and yards by the owner of the walk."""
import collections as C,json,pickle,sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903mg/readers'))
import cause; from table import idle
R,O=pickle.load(open(Path(sys.argv[1])/'bosses.pkl','rb')); SPEC=sys.argv[2].split(',') if len(sys.argv)>2 else None
for x in O:
    x['gaps']=idle(x['casts'],x['alive']); x['dpos']=x['pos']; x['swings']=[e[0] for e in x['ev'] if e[1]=='damage.done' and '"kind":"melee"' in e[2] and '"source"' not in e[2]]
if __name__!='__main__': ALL=O; O=[]
A=C.defaultdict(C.Counter);T=C.Counter();Y=C.defaultdict(C.Counter)
for x in O:
    if SPEC and x['spec'] not in SPEC or x['build'].startswith('58ad'): continue
    a=x['alive'][0][1]
    if a<20: continue
    k=(x['boss'][:12],x['spec']); T[k]+=a
    for l,s,_ in cause.causes(x): A[k][l]+=s
    own='none'; last=None
    for t,kk,p,px,py in x['ev']:
        if last and px is not None and 0<=t<=a: Y[k][own]+=math.hypot(px-last[0],py-last[1])
        if px is not None: last=(px,py)
        if kk=='owner.claim': d=json.loads(p); own=f"{d['owner']}:{d['caller']}"
        elif kk=='owner.release': own='none'
for k in sorted(A):
    print(f"== {k} {T[k]:.0f} s idle {100*sum(A[k].values())/T[k]:.1f}: "+'; '.join(f"{l} {100*s/T[k]:.1f}" for l,s in A[k].most_common(14)))
    print("     yards/100s: "+'; '.join(f"{l} {100*s/T[k]:.0f}" for l,s in Y[k].most_common(9)))
