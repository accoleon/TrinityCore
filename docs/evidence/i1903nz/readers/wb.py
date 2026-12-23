import json,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
for n in('retail','ours'):
    R=json.load(open(W+n+'.json'))
    print(n)
    for r in range(len(R['runs'])):
        if not R['runs'][r].get('hits',1): continue
        U=[x for x in R['units'] if x['run']==r and x['entry']==245146]
        out=[]
        riders={x['key'].split('.')[-1]:x for x in R['units'] if x['run']==r and x['entry']==245148}
        for x in U:
            h=[k[0] for k in x['hits']]; 
            if n=='retail' and x['taken'][0] is not None: h.append(x['taken'][0])
            if n=='ours': h+=[d[0] for d in x['dealt']]
            if not h: continue
            t0=min(h); s=lambda i:next((round(c[0]-t0,1) for c in x['casts'] if c[1]==i and c[2]=='begin'),None)
            out.append((round(t0),s(1246957),s(1246986),round((x.get('engaged') or [t0])[0]-t0,1)))
        out.sort()
        # delay relative to the pair's first contact
        print(R['runs'][r]['level'],out)
