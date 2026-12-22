"""Creatures whose fight began on a member that is not the tank: the spell and the member of the first damage, where they stood, the tank's distance."""
import lib,collections,math,bisect
C=collections.Counter();rows=[];N=collections.Counter()
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role;tg=P.gid['Tank'];pos=collections.defaultdict(list);H=collections.defaultdict(list);ch=[]
    for a,g,k,x,y,q in P.ev:
        if g and x is not None: pos[g].append((a,x,y))
        if g and k in('damage/done','damage/white'): H[q.get('target_guid')].append((a,g,q.get('spell'),k))
        if k=='pull/chain': ch.append((a,q['result'],q.get('spawn_id')))
    def at(g,t):
        v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1;return v[i][1:] if i>=0 else (1e6,1e6)
    seen=set()
    for a,g,k,x,y,q in P.ev:
        if k!='pull/engaged' or not 0<a<P.hoard or q['entry']==245567 or q['guid'] in seen: continue
        seen.add(q['guid']);N['all']+=1
        r=lib.ROLE.get(q['victim'][:4]); N[r]+=1
        if r in(None,'Tank'): continue
        h=[z for z in H[q['guid']] if z[0]<=a+.6]
        f=h[0] if h else None; vg=P.gid[r]
        d=math.dist(at(vg,a),(q['x'],q['y'])) if q.get('x') else -1
        tagged=any(abs(z[0]-a)<3 and z[2]==q.get('spawn_id') and 'tag' in z[1] for z in ch)
        key=(R[f[1]] if f else '-',f[2] if f else 'no damage')
        C[key[1]]+=1; rows.append((s,round(a,1),q['name'],q.get('spawn_id'),'pack' if q['in_pack'] else 'NOT in pack','victim',r,f'{d:.0f} yd',f"tank {math.dist(at(tg,a),at(vg,a)):.0f} yd",'first',key,'tagged' if tagged else ''))
print(dict(N));print(C.most_common(20));print('not in pack',sum(r[4]!='pack' for r in rows),'tagged',sum(r[-1]!='' for r in rows))
for r in rows: print(*r)
