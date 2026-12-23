import pickle,sys,collections as C
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers')
P=pickle.load(open('w/p/aa.pkl','rb')); F={}
for e in P['ev']:
    if e[3]=='keystone_forces' and e[4].get('entry'): F[e[4]['entry']]=e[4]['added']
print(F)
pickle.dump(F,open('w/F.pkl','wb'))
L=pickle.load(open('w/lite.pkl','rb'))
for k,s in L.items():
    if s['ent'] and (k[:3]!='qfb'):
        b=s['boss']; cut=[0,b[0][0],b[0][1],b[1][0],b[1][1],b[2][0],s['n']]
        o=[]
        ks=sorted((t,F.get(s['ent'][g],0)) for g,t in s['kill'].items())
        for i in range(6): o.append((round(cut[i+1]-cut[i]),sum(f for t,f in ks if cut[i]<=t<cut[i+1])))
        print(k,o,'total',sum(f for t,f in ks), 'mount phase kills')
        # by time
        for a in range(5):
            c=C.Counter(s['ent'][g] for g,t in s['kill'].items() if cut[a]<=t<cut[a+1] and F.get(s['ent'][g]))
            print('    ',a,dict(c))
