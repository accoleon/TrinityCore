from hits import *
O={241813:17949,241814:1203,241816:104253,245855:153689,241808:0,241809:0,241874:1395,241876:60603,241911:154286,241872:0,245752:104253}
tr=table(fights('dd5.pkl')+fights('cz7.pkl')); te=[('train',tr,1),('pr1 +24',table(fights('pr1.pkl','u')),1),('pr1 +20',table(fights('pr1.pkl','t')),1/1.4641)]
for nm,E,q in te:
    err=collections.defaultdict(lambda:[0,0,0])
    for e,D in E.items():
        if e not in O: continue
        H=st.mean(d['H'] for d in D)
        for d in D:
            for n,s in d['S'].items():
                if d['dur'].get(n,0)<W: continue
                g=('big hits (Striker, Spirit)' if e in(241816,245855) else 'others',('n1' if n==1 else 'n2-3' if n<4 else 'n4+'))
                for rule,p in (('+0.18',H*(1+.18*(n-1))),('one + mean rate',H+(n-1)*5*O[e]*q/4),('one',H),('+0.18 if small',H*(1+(.18 if H<5e5 else 0)*(n-1)))):
                    v=err[g+(rule,)]; v[0]+=p-s;v[1]+=abs(p-s);v[2]+=1
    print(nm)
    for k,v in sorted(err.items()): print('  ',k,'bias %.0fk abs %.0fk n %d'%(v[0]/v[2]/1e3,v[1]/v[2]/1e3,v[2]))
