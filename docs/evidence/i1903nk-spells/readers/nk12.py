from split import *
R=refside("24953478"); N=R['names']; new=pickle.load(open("/tmp/ng/new.pk","rb"))
for lab,o in [('log',R)]+[(o['label'],o) for o in new if o['label'] in('aa','ad','ag')]:
    m=next(x for x,s in o['members'].items() if s=='Shaman-Enhancement'); a=stack0(o['hits'])
    for name in('Tempest','Chain Lightning'):
        H=[h for h in o['hits'] if h[1]==m and nm(h[2],N)==name and a-2<=h[0]<a+60]
        g=[]
        for h in H:
            if g and h[0]-g[-1][0]<0.05 and g[-1][1][0][2]==h[2]: g[-1][1].append(h)
            else: g.append((h[0],[h]))
        print(lab,name,Counter(h[2] for h in H),'per strike',round(len(H)/max(1,len(g)),1))
        for t,z in g[:26]:
            print('   %5.1f'%(t-a),z[0][2],'n',len(z),'nc',[round(h[3]/1e3) for h in z if not h[6]][:9],'cr',[round(h[3]/1e3) for h in z if h[6]][:9])
