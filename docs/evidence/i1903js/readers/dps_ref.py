"""dps_ref.py: the reference's Nanea fight 1301-1398: damage a member a second by target, max health, cooldowns, heals"""
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903js/tree/docs/evidence/i1903jg/readers')
import pickle,collections as C
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work/pk/ref.pkl','rb')); a,b=1301.3,1397.6
T=C.defaultdict(C.Counter); 
for t,m,u,e,v in R['done']:
    if a<=t<=b: T[m][R['name'].get(e,e)]+=v
for m,v in T.items(): print(m,round(sum(v.values())/(b-a)/1e3),'k/s',{k:round(x/1e6,1) for k,x in v.most_common(6)})
print('party',round(sum(sum(v.values()) for v in T.values())/(b-a)/1e3))
