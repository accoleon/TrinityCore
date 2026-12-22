"""orphan.py: Insatiable Hungers completed by an effigy whose Spirit of Hunger was dead, had left its fight (all members dead since the summon) or still fought"""
import sys; from norm import *; from feasts import hoard
EF,SP,HUN=245567,245855,1238801
for a in sys.argv[1:]:
    tag,lvl=a.split(':'); K=C.Counter(); E=C.Counter()
    for r in (logs() if tag=='logs' else ours(tag)):
        if tag!='logs' and r['level']!=int(lvl): continue
        H=1e9; summ=sorted((c[0],c[2]) for c in r['C'] if c[3]==1238760)
        dead=sorted(r['D']); n=len(r['role'])
        rev=sorted((t,g) for t,g,w,k in r.get('raw',{}).get('died',[]) if w=='revived')
        wipes=[]; alive=set(r['role'])
        for t,k,g in sorted([(d[0],0,d[1]) for d in dead]+[(t,1,g) for t,g in rev]):
            (alive.discard if k==0 else alive.add)(g)
            if not alive: wipes.append(t)
        first=C.defaultdict(lambda:1e9)
        for b in r['B']:
            if b[3]==HUN: first[b[2]]=min(first[b[2]],b[0])
        for t,e,u,s,_ in r['C']:
            if s!=HUN: continue
            z=[x for x in summ if x[0]<=first[u]+.3]
            if not z: K['no summon seen']+=1; continue
            t0,sp=z[-1]; d=r['killed'].get((SP,sp))
            if d and d<t-.5: K['Spirit dead']+=1; E[r['name'],u]+=1
            elif any(t0<w<t for w in wipes): K['party wiped since']+=1; E[r['name'],u]+=1
            else: K['Spirit fighting, effigy age %s'%('<9' if t-t0<9 else '9-15' if t-t0<15.5 else '>15')]+=1
    print(a,dict(K),'effigies left behind that cast',len(E))
