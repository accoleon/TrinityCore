import pickle,collections as C,math,bisect,statistics as S,sys,json,sqlite3
L={k:v for k,v in pickle.load(open('/tmp/oq/logs.pkl','rb')).items() if not isinstance(v,str)}; O=pickle.load(open('/tmp/oq/ours.pkl','rb'))
N={'Leg Sweep','Shadowfury','Capacitor Totem','Chaos Nova','Shockwave','Static Charge'}
def conc(T): return max((sum(u<=t<u+.3 for t in T) for u in T),default=0)
def at(P,T,t,g=1.5):
    i=bisect.bisect(T,t)
    if not i or i>=len(P) or P[i][0]-P[i-1][0]>g: return None
    a,b=P[i-1],P[i]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
def logstuns():
    for k,v in L.items():
        A=[x for x in v['deb'] if x[4] in N and x[2] in('applydebuff','removedebuff')]; g=[]
        for x in A:
            if x[2]!='applydebuff': continue
            if g and x[0]-g[-1][0][0]<.5: g[-1].append(x)
            else: g.append([x])
        big=[q for q in g if len({x[1] for x in q})>5]
        for q in big:
            who={x[1] for x in q}; t=q[0][0]; ends=[x[0] for x in A if x[2]=='removedebuff' and x[1] in who and t<x[0]<t+6]
            if not ends or S.median(ends)-t<1.8: continue
            e=S.median(ends)-.05; nx=min([p[0][0] for p in big if p[0][0]>e]+[1e9])
            yield k,v,t,e,who,nx
def profile(sw,e,nx):   # sw: {creature:[t]}
    o=[]
    for a in range(0,20,2):
        T=[t for q in sw.values() for t in q if e+a<=t<e+a+2] if e+a+2<=nx else []
        o.append(conc(T)/len(T) if len(T)>=5 else None)
    return o
def show(name,P):
    print(f'{name:34} n {len(P):3}',' '.join('%2ds %s'%(2*i,'%.2f(%d)'%(S.median(c),len(c)) if c else '-') for i in range(10) for c in [[p[i] for p in P if p[i] is not None]]))
base=[];kinds=C.defaultdict(list);tab=C.Counter();det=C.defaultdict(list)
for k,v,t,e,who,nx in logstuns():
    sw=C.defaultdict(list)
    for x in v['sw']:
        if x[3]==v['tk'] and x[1] in who and e<=x[0]<e+24: sw[x[1]].append(x[0])
    p=profile(sw,e,nx)
    if p[0] is None or p[0]<.9: continue
    base.append(p); pt=[z[0] for z in v['pos']]
    ec=C.defaultdict(list); de=C.defaultdict(list)
    for x in v['ec']: ec[x[1]].append(x)
    for x in v['deb']:
        if x[4] in N or x[4] in('Kidney Shot','Cheap Shot','Hammer of Justice','Storm Bolt','Asphyxiate','Mighty Bash','Bash','War Stomp','Intimidation','Paralysis','Polymorph','Freezing Trap','Blind','Gouge','Sap',"Dragon's Breath",'Axe Toss','Maim','Incapacitating Roar','Psychic Scream','Infernal Awakening','Metamorphosis','Fel Eruption','Imprison'): de[x[1]].append(x)
    def klass(s,a,b):
        d=b-a
        if 1.94<=d<=2.06: return 'same'
        if any(a-.02<=x[0]<=b for x in ec[s]): return 'cast'
        if any(a<=x[0]<=b for x in de[s]): return 'stun'
        if min(abs(d-(2.006+.505*i)) for i in range(1,8))<.05: return 'half'
        P_=v['cpos'].get(s,[]); p1,p2=at(v['pos'],pt,a+2),at(P_,[z[0] for z in P_],a+2)
        if p1 and p2 and math.dist(p1,p2)>6: return 'reach,not half'
        if 2.34<=d<=2.44: return '2.4'
        return '<2.35' if d<2.34 else 'other'
    cl={s:[klass(s,a,b) for a,b in zip(q,q[1:])] for s,q in sw.items()}
    for s,c in cl.items():
        for (a,b),z in zip(zip(sw[s],sw[s][1:]),c):
            if a<min(nx,e+12):
                tab[z]+=1
                if z in('other','<2.35','reach,not half'): det[z].append((round(b-a,2),v['npc'][s[0]][1],k))
    for drop in('half','cast','stun','<2.35','other','reach,not half','2.4','all but half'):
        w={}
        for s,q in sw.items():
            r=[q[0]]
            for (a,b),z in zip(zip(q,q[1:]),cl[s]):
                d=b-a; hit=(z==drop) or (drop=='all but half' and z not in('half','same'))
                r.append(r[-1]+(2.006*max(1,round(d/2.006)) if hit else d))
            w[s]=r
        kinds[drop].append(profile(w,e,nx))
if __name__=='__main__':
    show('LOGS',base)
    for a,b in kinds.items(): show('  without '+a,b)
    n=sum(tab.values()); print({a:round(100*b/n,1) for a,b in tab.most_common()},n)
    for a,b in det.items(): print(a,b[:40])
