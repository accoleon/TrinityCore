exec(open('/tmp/i1903nx/est.py').read().split("E={")[0])
N={104:'Guardian',268:'Brewmaster',66:'Protection Paladin',250:'Blood Death Knight'}
for tag,fn in(('before',lambda x:(x['cur'],25)),('after',lambda x:(max(x['stag'],min(x['rate'],x['ev'])),12))):
    for sp,v in X.items():
        q=[]
        for x in v:
            l,h=fn(x)
            if x['now']-l+4*min(h,max(0,x['heal']))<35: q.append((l,x))
        low=sum(x['m10']<20 for x in v)
        print(tag,N[sp],'moments',len(v),'asks',len(q),'real over projected %.2f'%(sum(x['real'] for _,x in q)/max(1,sum(l for l,_ in q))) if q else '','| under 20 pct in 10 s: %d, of them asked %d'%(low,sum(x['m10']<20 for _,x in q)),'| runs allowed' if (sp==268 or tag=='before') else '| no run')
