"""walks.py DIR DB:RUN SUFFIX..: Nanea's first fight, every Earthquake: the marked members' walk (yards, whether to a clean, least-bad or unchanged place), its end's distance to the next member, landing hits"""
import sys
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
T=C.Counter(); L=C.Counter(); Y=[]; E=[]
for s in sys.argv[2:]:
    P=party(s); P['end']+=300e3 if not P['na'] else 0; Q=rows(P,['damage','avoid','death'])
    z=[t for t,m,f,ty,d,x,y in Q if f=='damage' and d.get('target_entry')==244889]
    if not z: continue
    a=z[0]; land=C.defaultdict(set)
    for t,m,f,ty,d,x,y in Q:
        if t<a: continue
        if f=='avoid' and d.get('spell_id')==1296722 and d['what']=='carried': T[d['chosen']]+=1; Y.append(d['travel_yd'])
        if f=='avoid' and d.get('spell_id')==1296722 and d['what']=='carried_end': E.append(d['nearest_member_yd'])
        if f=='damage' and ty=='taken' and d['spell']==1247366: 
            k=next((k for k in land if abs(k-t)<2),t); land[k].add(m); T['landing hits']+=1
    for v in land.values(): L[len(v)]+=1
print(dict(T)); print('members struck by a landing',sorted(L.items())); Y.sort(); E.sort()
print('walk yd median',Y[len(Y)//2],'most',Y[-1],'| next member at the end yd: least',round(E[0],1),'median',round(E[len(E)//2],1),'below 10:',sum(e<10 for e in E),'of',len(E))
