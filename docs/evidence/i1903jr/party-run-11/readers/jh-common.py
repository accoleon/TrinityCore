import pickle,json,math,bisect,sys,collections as C
DIR=__import__('os').environ.get('PICKLES','/tmp/i1903jh')
PULLS='''11000510 11000513 11000485 11000473 11000520 11000527 11000506 11000522 11000542 11000514 11000533 11000543 12197020 11000508 11000504 11000528 11000500 11000545
11000530 11000525 11000529 11000535 11000505 11000618 11000611 11000613 11000619 11000608 11000625 11000620 11000622 11000594 11000603 11000600 11000601'''.split()
def load(run,p=None):
    """the run's parties, each cut where route pull 12 and all before it are dead (never: the whole read)"""
    D=pickle.load(open(f'{DIR}/run{run}.pkl','rb'))
    if __import__('os').environ.get('WHOLE'): return D
    for P in D.values():
        K={str(json.loads(e[3])['spawn_id']):e[0] for e in P['ev'] if e[2]=='pull.kill'}
        if all(s in K for s in PULLS):
            lim=max(K[s] for s in PULLS)+3000; P['ev']=[e for e in P['ev'] if e[0]<=lim]; P['pos']={g:[q for q in v if q[0]<=lim] for g,v in P['pos'].items()}
    return D
def at(P,g,t,tol=4000):
    v=P['pos'].get(g)
    if not v: return None
    if g not in P.setdefault('ix',{}): P['ix'][g]=[q[0] for q in v]
    i=bisect.bisect_right(P['ix'][g],t)
    a=v[i-1] if i else None; b=v[i] if i<len(v) else None
    if a and b and b[0]-a[0]<tol:
        f=(t-a[0])/max(1,b[0]-a[0])
        if math.dist(a[1:3],b[1:3])<40: return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]),a[3]+f*(b[3]-a[3]))
    c=min([q for q in(a,b) if q],key=lambda q:abs(q[0]-t))
    return c[1:4] if abs(c[0]-t)<=tol else None
def d2(a,b): return math.dist(a[:2],b[:2]) if a and b else float('nan')
ROLE={'Viad':'tank','Kuko':'heal','Tret':'arms','Tufl':'feral','Saed':'rogue'}
def roles(P): return {g:ROLE[n[:4]] for g,n in P['M'].items()}
