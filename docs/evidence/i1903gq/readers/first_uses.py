from a5 import *
for k in (25,24,23,22,21):
    r=ref(KS[k]); u=[t for t,_,a in load(k)['casts'] if a==1291894 and t<r.hoard]; w=sorted(x['t'] for x in ref_rows(k))
    first=sorted(m[0] for m in r.mobs.values())
    print(k,'uses',[round(x) for x in u],'windows',[round(x) for x in w],'alive at use',[len(alive(r,x)) for x in u],'creatures first seen',[round(x) for x in first][:40])
