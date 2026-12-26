import sys,re,collections
sys.argv=[sys.argv[0]]+sys.argv[1:]
src=open(__file__.replace('owners.py','hp.py')).read().split("def short(n)")[0]
exec(src)
own=collections.Counter()
for b,c,n in st:
    f=[re.sub(r'\(.*','',x) for x in n]
    k=None
    for i,x in enumerate(f):
        if x=='World::SetInitialWorldSettings': k=f[i-1] if i else x; k=k if not k.startswith(('je_','void*','std::')) else x; break
        m=re.search(r'InitializeQueriesData\(QueryDataGroup\)::\$_(\d)',n[i])
        if m: k='InitializeQueriesData packets: '+['creature','gameobject','quest','quest POI'][int(m[1])]; break
    if k is None:
        k=next((x for x in f if re.match(r'(StartDB|DatabaseLoader|WorldSocketMgr|main|WorldUpdateLoop|Bot)',x)),'other threads')
    own[k]+=b
s=0
for k,b in own.most_common(45): s+=b; print('%8.1f %6.1f%%  %s'%(b/1048576,100*s/tot,k))
print('framework (a Bot* frame on the stack): %.1f MB'%(sum(b for b,c,n in st if any(re.match(r'(\(anonymous namespace\)::)?(Bot|sBot|LoadBot)',x) for x in n))/1048576))
