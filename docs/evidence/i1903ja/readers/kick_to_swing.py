import json,sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ja/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/'
for f in sys.argv[1:]:
    D=json.load(open(W+f)); U=C.Counter();S=C.Counter();T=C.Counter();g=[]
    for x in D['units']:
        e=x['entry']; s=sorted(h[0] for h in x['hits'] if h[1]==1); U[e]+=1; S[e]+=len(s); T[e]+=sum(b-a for a,b,_ in x.get('dealt',[]))
        if e==241814:
            for c in x['casts']:
                i=next((v[0] for v in x['ints'] if 0<=v[0]-c[0]<4),None)
                if c[2]=='begin' and i:
                    n=next((t for t in s if t>i),None)
                    if n and n-i<4: g.append(n-i)
    print(f,'tender kick to next swing',L.show(g))
    for e in U: print('  ',L.NAME.get(e,e),'units',U[e],'swings',S[e],'per s fought',round(S[e]/T[e],3) if T[e] else '-')
