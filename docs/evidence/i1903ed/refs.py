# every cached keystone fight and the friendly Bloodlust-class casts its cached pages hold
import importlib.machinery, importlib.util, sys, json, re, collections
def load():
    loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
    spec = importlib.util.spec_from_loader("mpc", loader); m = importlib.util.module_from_spec(spec); sys.modules["mpc"] = m
    loader.exec_module(m); return m
if __name__=='__main__':
    mpc=load(); C=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs")
    fights={}
    kinds=collections.defaultdict(collections.Counter)
    for n,q in C.index.items():
        m=re.search(r'code: "(\w+)"',q); code=m.group(1) if m else None
        if code and 'events(' in q:
            dt=re.search(r'dataType: (\w+)',q); f=re.search(r'fightIDs: ?\[([\d, ]*)\]',q)
            fl='F' if 'filterExpression' in q or re.search(r'(sourceID|targetID|abilityID):',q) else ''
            kinds[(code,f.group(1) if f else '?')][(dt.group(1) if dt else '?')+fl+('E' if 'Enemies' in q else '')]+=1
        if 'keystoneLevel' in q:
            d=C.page(n)['data']
            rep=d.get('reportData',{})
            for r in ([rep['report']] if rep.get('report') else []):
                for f in r.get('fights') or []:
                    if f.get('keystoneLevel') and code and 'id' in f: fights[(code,f['id'])]=(f.get('keystoneLevel'),(f.get('gameZone') or {}).get('id'),f.get('encounterID'),f.get('startTime'),f.get('endTime'))
    byz=collections.Counter((v[1],) for v in fights.values()); print(byz)
    for k,v in sorted(fights.items(),key=lambda x:-(x[1][0])):
        kk=kinds.get((k[0],str(k[1])))
        if kk and any(x.startswith('Casts') and 'E' not in x[5:] for x in kk): print(k,v,dict(kk))
