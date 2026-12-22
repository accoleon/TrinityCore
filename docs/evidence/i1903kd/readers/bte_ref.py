"""bte_ref.py: stacks of the reference Outlaw's Between the Eyes bonus 315341 (a double stack is logged as removebuff + applybuff twice), and how many seconds each cast's stacks last"""
import pickle,collections as C
B=[(t,e) for t,e in pickle.load(open('refbuffs.pkl','rb')) if e.get('abilityGameID')==315341 and e.get('sourceID')==5]
K=[(t,{x['type']:x.get('cost') for x in e.get('classResources') or []}) for t,e in pickle.load(open('refcasts.pkl','rb')) if e['type']=='cast' and e.get('sourceID')==5 and e['abilityGameID']==315341]
G=C.OrderedDict()
for t,e in B:
    k=next((x for x in G if abs(x-t)<.03),t); G.setdefault(k,[]).append(e)
s=0; up=C.Counter(); last=None; two=C.Counter(); err=C.Counter(); add=[]; drop=[]
for t,ev in G.items():
    ty=[e['type'] for e in ev]; n=s
    for e in ev:
        if e['type'] in('applybuffstack','removebuffstack'): n=e['stack']
    if ty.count('applybuff')>=2: n=s+2; two['double']+=1
    elif ty.count('applybuff')==1: n=1 if s==0 or 'applybuffstack' not in ty else n
    elif ty==['removebuff']: n=0
    if last is not None and t-last<30 and not (last<216<t): up[s]+=t-last
    if n>s: add.append((t,n-s))
    if n<s: drop.append((t,s-n))
    s=n; last=t
T=sum(up.values()); print('seconds at stacks',{k:round(v) for k,v in sorted(up.items())}); print('mean stacks',round(sum(k*v for k,v in up.items())/T,2)); print('double',two,'of casts',len(add))
L=C.Counter()
for t,k in add:
    cp=next((c.get(4) for u,c in K if abs(u-t)<.1),None)
    L[cp,tuple(round(u-t) for u,n in drop if abs((u-t)-round(u-t))<.06 and round(u-t) in(14,16,20,22))]+=1
print('combo points spent -> seconds to a drop',L.most_common(12))
