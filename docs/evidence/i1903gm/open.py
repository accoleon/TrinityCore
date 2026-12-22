"""For each fight begun on a member (not the tank), creature not an Effigy: the member's distance, the tank's victim/engaged rows, what the member was doing (assist reason, errand), and whether a rune with no own hit began it."""
import lib,collections,math,json
C=collections.Counter()
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role;ev=P.ev;seen=set();E=[]
    for i,(a,g,k,x,y,q) in enumerate(ev):
        if k=='pull/engaged' and 0<a<P.hoard and q['entry']!=245567 and q['guid'] not in seen:
            seen.add(q['guid'])
            r=lib.ROLE.get(q['victim'][:4])
            if r not in(None,'Tank'): E.append((a,r,q))
    groups=[]
    for a,r,q in E:
        if groups and a-groups[-1][0]<1.5: groups[-1][2].append(q)
        else: groups.append((a,r,[q]))
    for a,r,qs in groups:
        ids={q['guid'] for q in qs};W=[z for z in ev if a-1<=z[0]<=a+.6]
        runes=[z for z in W if z[2]=='damage/done' and z[5].get('spell')==1286970 and z[5]['target_guid'] in ids]
        own=[z for z in W if z[2] in('damage/done','damage/white') and z[5].get('target_guid') in ids and z[5].get('spell') not in(1286970,1310088,1310209,1287663)]
        spl=[z for z in W if z[2]=='damage/done' and z[5].get('spell') in(1310088,1310209) and z[5]['target_guid'] in ids]
        f=lambda v:min([z[0] for z in v],default=1e9)
        er=[z for z in ev if z[2] in('gate/use','boon/use') and 0<a-z[0]<25 and R.get(z[1])==r]
        w='own hit first' if f(own)<=min(f(runes),f(spl))-.001 else 'rune or splash with no own hit' if min(f(runes),f(spl))<1e9 and f(own)>min(f(runes),f(spl))+.05 else 'same tick' if f(own)<1e9 else 'no damage: walked into it'
        C[w]+=1;C[w+' (creatures)']+=len(qs)
        print(s,round(a,1),r,len(qs),collections.Counter(q['name'] for q in qs).most_common(3),w,'ERRAND' if er else '', [ (z[5].get('spell'),R.get(z[1])) for z in own[:2]])
print(C)
