"""replay.py [haste factor]: every recorded first and second gather decision of chains 12 and 21 put to the projection again: the candidates' chance with what the choice counted, and with the creatures the plan can foresee joining."""
from lib import *
import math
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ii/work/'
SP={int(l.split('\t')[0]):(int(l.split('\t')[1]),float(l.split('\t')[2]),float(l.split('\t')[3])) for l in open(W+'spawns.tsv').read().splitlines()[1:]}
RT=collections.defaultdict(list)
for l in open(W+'route.tsv').read().splitlines()[1:]:
    p,o,s,*_=l.split('\t'); RT[int(p)].append(int(s))
FORM={11000500:1,11000520:1,11000608:2,11000611:2,11000613:2,11000618:2,11000619:2,11000620:3,11000622:3,11000625:3}
TANK={12:(4349.8,-4951.1),21:(4300,-5035)}
def units(chain):
    pulls=range(1,9) if chain==12 else (10,11,12); U=[]
    for p in pulls:
        left=list(RT[p]); packs=[]
        while left:
            g=[left.pop(0)]; grew=True
            while grew:
                grew=False
                for s in list(left):
                    if any(math.dist(SP[s][1:],SP[x][1:])<=10 or (FORM.get(s) and FORM.get(s)==FORM.get(x)) for x in g): g.append(s); left.remove(s); grew=True
            packs.append(g)
        packs.sort(key=lambda g:min(math.dist(SP[s][1:],TANK[chain]) for s in g))
        U+=[((p,k),g) for k,g in enumerate(packs)]
    return U
def cands(chain):
    """[(units taken, spawns in order)] of the growing candidates"""
    U=units(chain); D=dict(U); order=[k for k,_ in U]; out=[]; last=None
    for p in range(1,len(order)+1):
        t=set(order[:p]); grew=True
        while grew:
            grew=False
            for k in order:
                if k not in t and any(math.dist(SP[a][1:],SP[b][1:])<=10 for q in t for a in D[q] for b in D[k]): t.add(k); grew=True
        if t!=last: out.append(([k for k in order if k in t],D)); last=t
    return out
def targets(f,ks,D,extra=()):
    k=mult(f['level'])/mult(24); g=[]; walked=0; prev=None
    for u in ks:
        a=SP[D[u][0]][1:]
        if prev: walked+=math.dist(prev,a)
        prev=a
        for s in D[u]: g.append((HP[SP[s][0]]*k,SP[s][0],walked/8))
    for e,s in extra: g.append((HP[e]*k,e,s))
    return g,max(f['d'].get('draw_model') or 13.0,walked/8+4)
def prob(L,f,ks,D,join):
    """join: [(chance, [(entry, second)])]; the expected chance over who comes"""
    def go(i,extra):
        if i==len(join):
            g,dr=targets(f,ks,D,extra); return chance(L,f,targets=g,draw=dr)
        p,e=join[i]
        if p>=.999: return go(i+1,extra+e)
        return p*go(i+1,extra+e)+(1-p)*go(i+1,extra)
    return go(0,[])
def size_(ks,D): return sum(len(D[u]) for u in ks)
def joins(chain,ks):
    if chain==12:
        s={u for u in ks}; j=[]
        if (7,0) not in s: j.append((1.0,[(SPIRIT,48.)]))
        if (8,0) not in s and (4,0) in s: j.append((.55,[(TENDER,16.),(GATHERER,16.)]))
        return j
    n=set(ks)
    if (11,1) in n: return [(1.0,[(SPIRIT,30.)])]
    if (11,0) in n: return [(.61,[(SPIRIT,35.)])]
    return []
if __name__=='__main__':
    L=NOW()
    for f in F:
        d=f['d']; ch=d['chain']
        if f['set'] not in ('ie','hx','ib') or ch not in (12,21) or d['beside'] or (ch==12 and d['seq']!=1) or not d['route_pulls'].startswith(('1.0','10.0')): continue
        o=[]
        for ks,D in cands(ch):
            if size_(ks,D)>17: break
            o.append(f"{size_(ks,D)}:{100*prob(L,f,ks,D,[]):.0f}>{100*prob(L,f,ks,D,joins(ch,ks)):.0f}")
        print(f['set'],f['key'][2][-2:],'+%d'%f['level'],ch,'recorded',d['candidates'],'chosen',d['chosen'],'met',len(met(f)),'| replay plain>with joiners',' '.join(o))
