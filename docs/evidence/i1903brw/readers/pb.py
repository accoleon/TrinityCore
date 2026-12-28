import pickle,json,bisect,sys
E=pickle.load(open(sys.argv[1] if len(sys.argv)>1 else '/tmp/brw/log.pkl','rb')); T0=float(sys.argv[2]) if len(sys.argv)>2 else 1795316223444-1795313041570+6700
tank=int(sys.argv[3]) if len(sys.argv)>3 else 4
s=lambda e:(e['timestamp']-T0)/1000
casts={}
for e in E[('Casts','Friendlies')]:
    if e.get('sourceID')==tank and e['type']=='cast': casts.setdefault(e['abilityGameID'],set()).add(round(s(e),2))
casts={k:sorted(v) for k,v in casts.items()}
def dd(l):
    o=[]
    for x in l:
        if not o or x-o[-1]>.06:o.append(x)
    return o
casts={k:dd(v) for k,v in casts.items()}
buffs={}
for e in E[('Buffs','Friendlies')]:
    if e.get('targetID')==tank: buffs.setdefault(e['abilityGameID'],[]).append((s(e),e['type']))
mel=[(s(e),e.get('hitType'),(e.get('sourceID'),e.get('sourceInstance'))) for e in E[('DamageTaken','Friendlies')] if e.get('targetID')==tank and e.get('abilityGameID')==1]
def up(sp,t):
    st=False
    for x,ty in buffs.get(sp,[]):
        if x>t+0.0: break
        if ty in('applybuff','refreshbuff','applybuffstack'): st=True
        if ty=='removebuff': st=False
    return st
if __name__=='__main__':
    from collections import Counter
    print(Counter(h for _,h,_ in mel)); pb=casts[119582]
    el=[p for p in pb if any(ty=='removebuff' and abs(x-p)<.12 for x,ty in buffs.get(1260619,[]))]
    print('PB',len(pb),'with Elevated removed',len(el), 'elev removals',sum(ty=='removebuff' for _,ty in buffs[1260619]))
    print({k:len(v) for k,v in casts.items() if k in(121253,100780,1241059,115399,115203)})
