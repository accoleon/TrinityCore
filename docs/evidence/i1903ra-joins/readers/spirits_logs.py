"""Two Spirits of Hunger alive at once in the logs: per log the first and last event of each until second 420 and the overlaps. uv run --with click spirits_logs.py"""
import importlib.util, importlib.machinery, sys, glob, os, collections as C
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); n=0; hit=0
for p in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    run=os.path.basename(p)[:-5]
    try: r=mc.resolve_ref(run,cache); act,ab=r.master()
    except mc.Fail: continue
    S=C.defaultdict(list)
    for ty,side in (('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Casts','Enemies')):
        for e in r.events(ty,side,check=False):
            for w in ('source','target'):
                if act.get(e.get(w+'ID'),{}).get('gameID')==245855: S[e[w+'ID'],e.get(w+'Instance',0)].append(r.fs(e['timestamp']))
    if not S: continue
    n+=1; V=sorted((min(v),max(v),len(v),u) for u,v in S.items() if min(v)<420); o=[(round(a[0]),round(a[1]),a[2],round(b[0]),round(b[1]),b[2]) for i,a in enumerate(V) for b in V[i+1:] if b[0]<a[1]-1]
    hit+=bool(o)
    if o: print(run,o)
print('logs with a Spirit',n,'with two at once',hit)
