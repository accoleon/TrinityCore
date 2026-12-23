import json,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
for n in('retail','ours'):
    R=json.load(open(W+n+'.json'))
    if n=='ours': break
    for s,name in((77505,'Earthquake'),(118905,'Capacitor Totem'),(132168,'Shockwave'),(408,'Kidney'),(207171,'x')):
        g=C.Counter();a=C.Counter();N=0
        for x in R['units']:
            if x['level']<10 or x['entry'] not in(241808,241813,241816,241872,241876,241809): continue
            h=sorted(k[0] for k in x['hits'] if k[1]==1); cc=sorted(k[0] for k in x['cc'])
            sp=sorted(k[0] for k in x['cc'] if k[1]==s)
            for p,q in zip(h,h[1:]):
                if q-p>7: continue
                c=[t for t in cc if p-3<t<q]
                e=[t for t in sp if p+.2<t<p+2]
                if len(e)==1 and len([t for t in c if t!=e[0]])==0:
                    N+=1; g[round((q-p)*4)/4]+=1; a[round((q-e[0])*4)/4]+=1
        print(name,N,'gap',{k:round(100*v/N) for k,v in sorted(g.items()) if v*50>N}); print('    stun to swing',{k:round(100*v/N) for k,v in sorted(a.items()) if v*50>N})
