import pickle
X=pickle.load(open('ext_sb.pkl','rb'))
for x in X:
    if x['side']=='log' and x['name'] in('22537757','23320902','24953478','27648502'): pass
    f=[r for r in x['taken'] if r[2] in('Feast of Misery','1238725')]
    ts=sorted({round(r[0],1) for r in f}); ch=[]
    for t in ts:
        if ch and t-ch[-1][-1]<2.6: ch[-1].append(t)
        else: ch.append([t])
    sp=[(round(b,1),round(e,1)) for n,(b,e) in x['life'].items() if 'Spirit' in n]
    out=[]
    for c in ch:
        a,b=c[0],c[-1]
        h=[r for r in f if a<=r[0]<=b+.1]
        mem={}
        for r in h: mem.setdefault(r[1],[]).append(round((r[4]+r[5])/1e3))
        lost=sum(r[4] for r in x['taken'] if a-.5<=r[0]<=b+.5)/1e6
        out.append(f"{a:.0f}-{b:.0f} ({len(h)} hits, max {max(max(v) for v in mem.values())}k, party lost {lost:.1f}M)")
    print(x['name'],'Spirit',sp,'dead',[f'{t:.0f}{r[0]}' for t,r in x['dead'] if t<200][:3],'|',' ; '.join(out))
