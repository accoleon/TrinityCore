"""What the four rules of i1903gm would have changed in party run 1 before The Hoardmonger. Counts events the rule forbids at the moment they happened; what the fight does afterwards is not replayed."""
import lib,collections,math,bisect,re
PROC=(1286970,1310088,1310209,1287663)
sp={}
for l in open('/tmp/gm/spawns.txt'):
    v=l.strip().split('\t')
    try: sp[int(v[0])]=(int(v[1]),float(v[2]),float(v[3]),int(v[4]))
    except Exception: pass
C=collections.Counter();gone=[];ways=[]
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role;tg=P.gid['Tank'];pos=collections.defaultdict(list);F=collections.defaultdict(dict);eng={};own=collections.defaultdict(list);last={}
    for a,g,k,x,y,q in P.ev:
        if g and x is not None: pos[g].append((a,x,y))
        if k in('damage/done','damage/white') and g:
            m=str(q.get('target_guid','')); 
            if not m.startswith('Creature'): continue
            last[int(m.split('-')[-1],16)]=a
            if q.get('spell') not in PROC: F[m].setdefault(g,(a,q.get('spell')));own[m].append((a,g))
        if k=='pull/engaged': eng.setdefault(q['guid'],(a,lib.ROLE.get(q['victim'][:4]),q['entry'],q.get('spawn_id')))
    def at(g,t):
        v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1;return v[i][1:] if i>=0 else (1e6,1e6)
    # rule 1: a rune (or its splash) on a creature nobody had struck with a spell of its own in the 60 ms round it
    seen=set()
    for a,g,k,x,y,q in P.ev:
        if k!='damage/done' or q.get('spell') not in PROC[:3] or not 0<a<P.hoard: continue
        m=q['target_guid']; C['proc hits']+=1
        e=eng.get(m)
        if e and e[2]!=245567 and e[1] not in(None,'Tank') and abs(e[0]-a)<=.7 and m not in seen:
            # any own hit of this member on any creature in the same 60 ms: the proc had an enemy of its own
            if not any(abs(z[0]-a)<=.06 and z[1]==g for v in own.values() for z in v): seen.add(m);C['1: creatures woken by a proc of a cast on the member itself']+=1
    C['fights begun on a member']+=sum(1 for m,e in eng.items() if 0<e[0]<P.hoard and e[2]!=245567 and e[1] not in(None,'Tank'))
    # rule 3: a member's own first hit on a spawned creature that was on the tank, not struck by it, the member more than 17 yd from the tank
    for m,f in F.items():
        e=eng.get(m)
        if not e or e[2]==245567 or not e[3] or not 0<e[0]<P.hoard or e[1]!='Tank': continue
        o=sorted((v[0],g) for g,v in f.items() if g!=tg)
        if not o or o[0][0]<e[0] or (tg in f and f[tg][0]<=o[0][0]): continue
        C['3: creatures on the tank first struck by a member']+=1
        if math.dist(at(o[0][1],o[0][0]),at(tg,o[0][0]))>17:
            C['3:   with the member more than 17 yd from the tank']+=1
            C['3:   and a swing of it on a member in the next 8 s']+=any(k=='damage/taken' and q.get('source_guid')==m and q.get('spell')==0 and g!=tg and o[0][0]<=a<=o[0][0]+8 for a,g,k,x,y,q in P.ev)
    # rule 2: target orders closed as need_gone while their target lived on
    for a,g,k,x,y,q in P.ev:
        if k=='controller/order' and q['kind']=='target' and q['reason']=='need_gone' and 0<a<P.hoard and last.get(q['target_guid'],0)>a+3:
            t2=min([z[0] for z in P.ev if z[2]=='controller/order' and z[5]['kind']=='target' and z[5]['state']=='issued' and z[0]>a],default=a); far=[R[h] for h in R if P.alive(h,a) and math.dist(at(h,a),at(g,a))>150]
            gone.append((s,round(a,1),R.get(g),q['target'],'next order after s',round(t2-a,1),'members over 150 yd away',far))
    # rule 4: the ways of members over 25 yd from the tank onto a creature that then began its fight on them
    for m,e in eng.items():
        if not 0<e[0]<P.hoard or e[2]==245567 or e[1] in(None,'Tank') or e[3] not in sp: continue
        g=P.gid[e[1]];d=math.dist(at(g,e[0]),at(tg,e[0]))
        q=sp[e[3]]
        if d>25 and any(z[2] in('gate/use','boon/use') and R.get(z[1])==e[1] and 0<e[0]-z[0]<20 for z in P.ev): ways.append((s,round(e[0],1),e[1],e[3],'spawn',(round(q[1]),round(q[2])),'nearest to its spawn in the 4 s before',round(min(math.dist((x,y),(q[1],q[2])) for a,x,y in pos[g] if e[0]-4<a<=e[0]+.1),1),'walks' if q[3] else 'stands'))
for k,v in sorted(C.items()): print(v,k)
print('2: orders closed with their target alive',len(gone));[print('  ',*z) for z in gone]
print('4: errand ways into a pack',len(ways));[print('  ',*z) for z in ways]
