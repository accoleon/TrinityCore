import json,collections as C,sys
o=json.load(open(sys.argv[1])); g=C.defaultdict(C.Counter); w=C.Counter()
K=('i1903ea','i1903gf','i1903gv','i1903gz','i1903hm','i1903hv','i1903hw','i1903ie')
for r in o:
    if r['f'][:7] in K:
        g['+%s'%r['lv']][r['oc']]+=1
        if r['dead']: w[r['dead'][0][1]]+=1
for k,v in sorted(g.items()): print(k,sum(v.values()),dict(v))
print('first dead',dict(w))
