import pickle,collections,statistics as st
F=[f for d in ('dd','df','dn','de') for f in pickle.load(open(f'f_{d}.pkl','rb'))]
A=collections.defaultdict(list); sp=collections.defaultdict(list); ent=collections.defaultdict(list)
def feats(f):
    T=max(1,int(f['o']['fight_s'])+1); role={m.split(':')[0]:m.split(':')[1] for m in f['d']['members'].split()}
    r=dict(T=T); per={}
    for n,ro in role.items():
        L=[0]*(T+3);S=[0]*(T+3);H=[0]*(T+3); E=collections.defaultdict(lambda:[0]*(T+3))
        for (m,e,s,t),v in f['dmg'].items():
            if m==n and 0<=t<T+3: L[t]+=v; E[(e)][t]+=v
        for (m,self,t),v in f['heal'].items():
            if m==n and 0<=t<T+3: (S if self else H)[t]+=v
        w=lambda a,k:max(sum(a[i:i+k]) for i in range(len(a)))
        per[n]=dict(role=ro,L=sum(L)/T,S=sum(S)/T,H=sum(H)/T,hp=f['maxhp'].get(n,0),sp5=w(L,5),pk10L=w(L,10)/10,pk10S=w(S,10)/10,pk10H=w(H,10)/10,E5={e:w(a,5) for e,a in E.items()},spk_e=max(E.items(),key=lambda x:w(x[1],5))[0] if E else 0)
    r['per']=per; return r
if __name__=='__main__':
    for f in F:
        r=feats(f); A[(f['d']['route_pulls'],f['d']['chosen'])].append((f,r))
    m=st.median
    print("pulls n cnt kill | T | tank L S H k/s, hp, sp5/hp | oth(sum) L S H | worst oth sp5/hp med p90 | healer H capacity: sum H 10s peak")
    for k,L in sorted(A.items(),key=lambda x:-len(x[1])):
        if len(L)<2: continue
        kl=sum(f['o']['outcome']=='kill' for f,_ in L)
        t=[p for _,r in L for p in r['per'].values() if p['role']=='t']
        o=[[p for p in r['per'].values() if p['role']!='t'] for _,r in L]
        w=sorted(max(p['sp5']/max(p['hp'],1) if p['hp'] else 0 for p in x) for x in o)
        print(k[0],k[1],len(L),kl,'|',m(r['T'] for _,r in L),'|',*(round(m(p[q] for p in t)/1e3) for q in 'LSH'),round(m(p['hp'] for p in t)/1e6,2),round(m(p['sp5']/max(1,p['hp']) for p in t),2),'|',*(round(m(sum(p[q] for p in x) for x in o)/1e3) for q in 'LSH'),'|',round(m(w),2),round(w[int(len(w)*.9)],2),'| ext heal/s',round(m(sum(p['H'] for p in r['per'].values()) for _,r in L)/1e3),'deaths',round(sum(len(f['deaths']) for f,_ in L)/len(L),2))
    # spike per entry on a non-tank member within 5s
    X=collections.defaultdict(list)
    for f in F:
        r=feats(f)
        for n,p in r['per'].items():
            for e,v in p['E5'].items():
                if p['hp']: X[(e,p['role']=='t')].append(v)
    for k,v in sorted(X.items(),key=lambda x:-st.median(x[1])):
        v.sort(); print(k,len(v),'med',round(v[len(v)//2]/1e3),'p90',round(v[int(len(v)*.9)]/1e3))
    dk=collections.Counter()
    for f in F:
        for n,s,e,sp in f['deaths']: dk[(e,sp)]+=1
    print(dk.most_common(20))
