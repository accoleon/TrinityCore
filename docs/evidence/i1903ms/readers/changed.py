"""changed.py: the gathers one of the two projections takes and the other refuses, and those of i1903kt; with a death: how many each refuses."""
import replay as R
base,tree=R.libs()
n=[0,0]
for f in R.F:
    if not R.judged(f): continue
    R.rows(False); b,bo=R.project(base,f); R.rows(True); t,to=R.project(tree,f); l=R.limit(f)
    if R.died(f): n[0]+=b>l; n[1]+=t>l
    if (b>l)!=(t>l) or f['src']=='kt': print(f['src'],f['spec'][:5],f['level'],round(f['at']),'n',len(R.targets(f)),'bes' if R.beside(f) else '','| %.2f -> %.2f (t %.2f o %.2f | t %.2f o %.2f) lim %.2f'%(b,t,bo[0],bo[1],to[0],to[1],l),'kill %d fought %d'%(bo[2],f['fight_s'] if f['src']=='ref' else f['o']['fight_s']),'DIED' if R.died(f) else '',[(round(x[0]),x[1],x[2]) for x in f['deaths'][:3]])
print(n)
