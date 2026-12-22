"""Every finished Insatiable Hunger that had two or more living members within its 60 yd: what the living dealers were ordered to in its last 3 s."""
import lib,collections,pickle,bisect,math
OUT=pickle.load(open('eff.pkl','rb'));tot=collections.Counter();per=collections.defaultdict(collections.Counter);tank=collections.Counter();rows=[]
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role
    pos=collections.defaultdict(list);od=collections.defaultdict(list)
    for a,g,k,x,y,q in P.ev:
        if g and x is not None: pos[g].append((a,x,y))
        if g and k=='controller/order' and q['kind']=='target': od[g].append((a,q['order_id'],q['target_entry'],q['target_guid'],q['role'],q['state']))
    def at(g,t):
        v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1;return v[i][1:] if i>=0 else (1e6,1e6)
    def order(g,t):
        o=None
        for z in od[g]:
            if z[0]>t: break
            if z[5] in('issued','accepted','fired'): o=z
            elif o and o[1]==z[1]: o=None
        return o
    for S,c,t0,end,e,n in OUT:
        if S!=s: continue
        i=0
        for b in e['b']:
            t=b+6
            if end<t-.05: continue
            i+=1
            d={g:math.dist(at(g,t-1),e['xy']) for g in R if P.alive(g,t-1)}
            hit=[g for g in d if d[g]<=60]
            if len(hit)<2: tot['nobody or one member within 60 yd']+=1; continue
            dl=[g for g in d if R[g] in('Feral','Arms','Outlaw')]
            o={g:order(g,t-1) for g in dl}
            tk=d.get(P.gid['Tank'])
            on=[g for g in dl if o[g] and o[g][3]==c]
            gd=[g for g in dl if o[g] and o[g][4]=='guard']
            sm=[g for g in dl if o[g] and o[g][2]==245855]
            oe=[g for g in dl if o[g] and o[g][2]==245567 and o[g][3]!=c]
            fr=[g for g in dl if not o[g]]
            near='tank' if tk is not None and tk<=9.5 else 'far'
            if not dl: w='no dealer alive'
            elif on: w=f"ordered ({'first cast' if i==1 else 'later cast'})"
            elif len(gd)==len(dl): w=f"all {'living ' if len(dl)<3 else ''}dealers on guard orders"
            elif gd and (sm): w='guards and Spirit orders'
            elif gd: w='guards, others without an order'
            elif oe: w='another Effigy first'
            elif sm: w='Spirit first'
            else: w='no order at all'
            tot[(near,w)]+=1; rows.append((s,round(t),c,i,near,w,{R[g]:round(v) for g,v in d.items()}))
print(sum(v for k,v in tot.items()))
for k,v in tot.most_common(): print(v,k)
pickle.dump(rows,open('cause.pkl','wb'))
with open('cause-rows.txt','w') as f:
    for r in rows: print(*r,file=f)
