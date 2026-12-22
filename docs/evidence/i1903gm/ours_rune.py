"""Rune of Unleashed Fire 1286970 in party run 1 before The Hoardmonger: whether the struck creature was one the caster had just hit, and the fights that began on a member within 1 s of a rune on that creature."""
import lib,collections,math,bisect
T=collections.Counter();per=collections.Counter()
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role;own=collections.defaultdict(list);fst={};eng={};rune=[]
    for a,g,k,x,y,q in P.ev:
        if not 0<a<P.hoard: continue
        if k=='pull/engaged': eng.setdefault(q['guid'],(a,lib.ROLE.get(q['victim'][:4]),q['entry'],q['name']))
        if k in('damage/done','damage/white') and g and str(q.get('target_guid','')).startswith('Creature'):
            m=q['target_guid'];sp=q.get('spell')
            if sp==1286970:
                T['hits']+=1;rune.append((a,g,m));v=[z for z in own[g][-60:] if a-z[0]<=1]
                T['struck a creature the caster hit in the last second' if any(z[1]==m for z in v) else 'struck another creature' if v else 'no own hit in the last second']+=1
            elif sp not in(1310088,1310209): own[g].append((a,m))
            if m not in fst: fst[m]=(a,sp,g)
    for m,(a,r,e,n) in eng.items():
        if e==245567: continue
        near=[z for z in rune if z[2]==m and abs(z[0]-a)<=.7 and z[0]<=fst[m][0]+.3] if m in fst else []
        if near and fst[m][0]>=a-.7: T['creature whose fight began with a rune on it']+=1; T['  of them on a member',]+=r not in('Tank',None); per[s]+=1
    # packs woken: any engaged on a member within 0.7 s of a rune that struck a creature not engaged before
    woke=[z for z in rune if z[2] in eng and eng[z[2]][0]>=z[0]-.7 and eng[z[2]][0]<=z[0]+.7 and eng[z[2]][2]!=245567 and fst[z[2]][0]>=z[0]-.3]
    for m,(a,r,e,n) in eng.items():
        if e!=245567 and r not in('Tank',None):
            T['fights begun on a member']+=1
            T['  within 0.7 s of a rune that struck an idle creature']+=any(abs(z[0]-a)<=.7 for z in woke)
print(dict(T));print(per)
