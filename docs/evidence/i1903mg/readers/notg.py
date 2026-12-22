import sys,re;sys.argv=["x"]
from cause import *
r,o=pickle.load(open('gaps.pkl','rb'))
def lst(pat,n):
    L=[]
    for x in o:
        if x['spec']=='Subtlety' or x['alive']<5: continue
        for k,s,a in causes(x):
            if re.search(pat,k): L.append((s,a,x))
    L.sort(key=lambda z:-z[0]); return L

for s,a,x in lst('^no target',0)[:30]:
    pre=[(t,json.loads(p)) for t,k,p,_,_ in x['ev'] if k=='target.assist' and t<=a+0.5]
    d=next((d for t,d in reversed(pre) if d['what']=='drop'),{})
    after=C.Counter(k for t,k,p,_,_ in x['ev'] if a<t<a+s); own=[(json.loads(p)['owner']) for t,k,p,_,_ in x['ev'] if a-3<t<a+s and k=='owner.claim']
    print(f"{x['run']} {x['party']} {x['spec']} {x['sec']} t={a:.0f} {s:.1f}s end-of-section {x['hi']-a-s:.0f} drop: {d.get('target')} | {d.get('reason','')[:70]} | {after.most_common(4)} {own[:4]}")
