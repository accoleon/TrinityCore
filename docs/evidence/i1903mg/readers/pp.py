"""pp.py: a ground area a dealer is taken out of again within 1.5 s of having left it: how often, and the idle seconds in it, by the layer that walked it back."""
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); A=C.Counter(); N=C.Counter(); I=C.Counter(); ST=C.Counter(); dps={}
for sp in ('Arms','Elemental','Outlaw','Feral'):
    v=[x for x in o if x['spec']==sp and x['alive']>5]; dps[sp]=sum(x['dmg'] for x in v)/sum(x['alive'] for x in v)/1e6
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5: continue
    chains=[]; clr=None; cur=None; beg=None; last=None; lay=None; seq=None
    for t,k,p,px,py in x['ev']:
        if k=='avoid.hazard':
            d=json.loads(p)
            if d['what']=='clear': clr=t; continue
            key=(d.get('spell_id'),round(d.get('hazard_x') or 0,1),round(d.get('hazard_y') or 0,1),d['what'])
            back=clr is not None and t-clr<1.5
            if back:
                N[d.get('spell'),'back same' if seq and key in seq[2] else 'back other', lay]+=1
                if not seq: seq=[beg,t,{last,key},d.get('spell')]
                seq[1]=t; seq[2].add(key)
            elif clr is not None or cur is None:
                if seq: chains.append(seq); seq=None
                beg=t
                N[d.get('spell'),'first','']+=1
            last=key; cur=t; clr=None if back or clr is not None else clr
        elif k=='owner.claim': 
            d=json.loads(p)
            if d['owner']!='hazard': lay=d['owner']+':'+d['caller']
        elif k=='spacing.posture':
            lay='posture '+json.loads(p)['what'] if 'geom' not in p[:30] else lay
        elif k=='encounter.walk': pass
    if seq: chains.append(seq)
    for a,b,s,sp in chains:
        w=sum(max(0,min(q,b+.5)-max(p,a)) for p,q in x['gaps']); I[sp]+=w; ST[sp]+=w*dps[x['spec']]; A[sp]+=1
for k,v in N.most_common(40): print(v,k)
for k,v in ST.most_common(10): print(k,A[k],'chains',round(I[k]),'s idle',round(v),'M')
