"""longgap.py: what the paladin did in gaps of 9 s and more between two Judgments during a fight: per key the share of Holy Shocks at an enemy cast on the move, the lowest health and the member it healed"""
import ev,keys,collections as C,bisect,sys
import hp as H
ab={**H.NAME,31884:'AW'}
tot=C.Counter();n=0
for P in ev.load():
    if P['s'] not in('aa','ba','ac'): continue
    o=keys.build(P);g=P['g'];cur={};S=[];cs=[];mv=[]
    for e in P['ev']:
        t,w,f,y,d=e[:5]
        if t>o['end']: break
        if f=='damage' and y=='taken' and w in P['mem']: cur[w]=100*d['hp']/d['max_hp'];S.append((t,min(cur.values())))
        elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'): cur[int(d['target_guid'].split('-')[-1],16)]=100*d['target_hp']/d['target_max_hp'];S.append((t,min(cur.values())))
        if w==g and f=='rotation' and y=='cast' and d.get('what') in('moving_cast','not_cast'): mv.append((t,d['spell'],d['what'],d.get('line'),d.get('result')))
        if w==g and f=='rotation' and y in('cast_verified','cast_unverified'): cs.append((round(t-(d.get('read_ms') or 0)/1000,1),d['spell'],bool(d.get('target_entry')),d.get('cast_distance')))
    cs.sort(); T=[x[0] for x in S]
    j=[c for c in cs if c[1] in(275773,1241413)]; k=0
    for a,b in zip(j,j[1:]):
        if b[0]-a[0]<9 or not any(x<=a[0] and b[0]<=y for x,y in o['fights']): continue
        n+=1; mid=[c for c in cs if a[0]<c[0]<b[0]]
        for c in mid:
            m=any(abs(x[0]-c[0])<.3 and x[1]==c[1] and x[2]=='moving_cast' for x in mv); tot[ab.get(c[1],c[1]),'enemy' if c[2] else 'ally','moving' if m else 'standing']+=1
        if k<6: k+=1; print(P['s'],a[0],round(b[0]-a[0],1),[(round(c[0]-a[0],1),ab.get(c[1],c[1]),'E' if c[2] else 'a',round(S[max(0,bisect.bisect_right(T,c[0])-1)][1]),'mv' if any(abs(x[0]-c[0])<.3 and x[2]=='moving_cast' for x in mv) else '') for c in mid])
print(n,tot.most_common(20))
