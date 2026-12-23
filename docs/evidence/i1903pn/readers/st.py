import pickle,sys,collections as C,statistics as S,bisect
D=pickle.load(open('/tmp/pn/no.pkl','rb')); BOSS={241812,244100,246404}; L={2825,32182,80353,390386,264667,1243972}
N=D['names']
def spans(a,ids,ref):
    on=None;o=[]
    for x in a:
        if x[2] in ids:
            w=x[1]
            if w in('applybuff','apply'):
                if on is None:on=x[0]
            elif w in('removebuff','remove') and on is not None:o.append((on,x[0]));on=None
    if on is not None:o.append((on,on+40))
    return o
def wins(p,lo,hi,ids,ref):
    W=C.defaultdict(list);K=C.defaultdict(set)
    for x in p['d']:W[int(x[0]//5)].append(x)
    for t,s in p['c']:K[int(t//5)].add((s,round(t*2)))
    sp=spans(p['a'],ids,ref)
    o=[]
    for k,v in W.items():
        n=len({x[4] for x in v})
        if lo<=n<=hi and not any(x[5] in BOSS for x in v):
            h=any(a<=k*5+2.5<b for a,b in sp)
            o.append((n,k*5,sum(x[2] for x in v)/5000,h,v,[s for s,_ in K.get(k,())]))
    return o
if __name__=='__main__':
  for spec in sys.argv[1].split(','):
    for lo,hi in((5,7),(8,10),(11,13),(14,16),(17,30)):
        for g in('ref','logs','ours'):
            ws=[]
            if g=='ours': src=[X[spec] for k,X in D['ours'].items() if spec in X]
            elif g=='ref': src=[D['ref']['26968381'][spec]] if spec in D['ref']['26968381'] else []
            else: src=[X[spec] for r,X in D['ref'].items() if spec in X and r!='26968381']
            for p in src: ws+=wins(p,lo,hi,L,g!='ours')
            for h in(False,True):
                w=[x for x in ws if x[3]==h]
                if not w: continue
                print(spec,lo,hi,g,'HERO' if h else 'none',len(w),'meanN %.1f'%S.mean(x[0] for x in w),'k/s %.0f'%S.mean(x[2] for x in w),'per N %.0f'%(S.mean(x[2] for x in w)/S.mean(x[0] for x in w)))
