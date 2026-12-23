import pickle
A={n:pickle.load(open('/tmp/qx/tankrows'+x+'.pkl','rb')) for n,x in(('qr',''),('qf','qf'))}
at=lambda r,f,s,top:min(top,max(f,f+s*r['x']))
E=lambda q,f,s,top:(sum(r['n']*((r['lost']-r['raw']*r['reach']*at(r,f,s,top))/1e3)**2 for r in q)/sum(r['n'] for r in q))**.5
B=lambda q,f,s,top:sum(r['lost']*r['n'] for r in q)/sum(r['n']*r['raw']*r['reach']*at(r,f,s,top) for r in q)
G=[(f/100,s/10,t/100) for f in range(20,125,5) for s in range(0,41,2) for t in(100,125)]
big=lambda q:[r for r in q if r['raw']>4.5e5]
for lab,sel in(('all',lambda r:1),('no deaths',lambda r:not r['dd'])):
    S={n:[r for r in q if sel(r)] for n,q in A.items()}; S['both']=S['qr']+S['qf']
    for n,q in S.items():
        b=min((E(q,*g),g) for g in G); o=S['qf' if n=='qr' else 'qr']
        print(lab,n,len(q),'now rms %.1f bias %.2f big %.2f'%(E(q,.45,3,1.25),B(q,.45,3,1.25),B(big(q),.45,3,1.25)),'| best',b[1],'rms %.1f'%b[0],'bias %.2f big %.2f'%(B(q,*b[1]),B(big(q),*b[1])),'| on the other set rms %.1f (now %.1f) big %.2f'%(E(o,*b[1]),E(o,.45,3,1.25),B(big(o),*b[1])))
    for lv in(20,24):
        q=[r for r in S['both'] if r['lv']==lv]
        for g in((.45,3,1.25),(.45,2,1.25),(.45,1.5,1.25),(.45,1,1.25),(.6,1,1.25)): print('   ',lv,g,'rms %.1f bias %.2f big %.2f'%(E(q,*g),B(q,*g),B(big(q),*g)))
