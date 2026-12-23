import pickle,json
D=pickle.load(open('/tmp/nx/no.pkl','rb')); O=pickle.load(open('/tmp/nx/dk.pkl','rb'))
NM={55233:'VB',48792:'IBF',49028:'DRW',48743:'Pact',49039:'Lich',48707:'AMS'}
for s,T in (('ba',984.5),('bd',848),('bd',1350),('bb',466.8),('bb',1067.2),('bb',1553),('bc',1040.3),('bc',1056)):
    k=next(k for k in D if k.endswith(' '+s)); v=D[k]; f=lambda t:(t-v['start'])/1000; L={}
    for e in O[v['guid']]:
        if e[3] in('cast_verified','cast_unverified','cast'):
            try: d=json.loads(e[4])
            except: continue
            if d.get('spell') in NM and f(e[0])<T: L.setdefault(NM[d['spell']],[]).append(round(f(e[0]))) if not L.get(NM[d['spell']]) or f(e[0])-L[NM[d['spell']]][-1]>2 else None
    print(s,T,{a:[round(T-x) for x in b[-4:]] for a,b in L.items()})
    for e in O[v['guid']]:
        if T-25<f(e[0])<T+1 and (e[2]=='timeline' or e[3]=='reserve' or (e[2]=='controller' and 'efens' in e[4])): print('    %.1f'%(f(e[0])-T),e[2],e[3],e[4][:420])
