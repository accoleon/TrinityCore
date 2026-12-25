# the logged Glacial Tombs 1241463 of the Avatars of Determination: every member's distance to the Avatar as the tomb lands, as Pulverize 1240280 begins and as it lands,
# and when its tomb broke. usage: logtombs.py [all]
import pickle,sys,collections as C,statistics as S
E='/home/accoleon/wowmidnight-runtime/evidence/'
refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); A=pickle.load(open(E+'i1903np-ridge/work/avatar.pkl','rb'))
MEL={'DeathKnight-Blood','Warrior-Arms','Rogue-Subtlety','Shaman-Enhancement','Hunter-Survival','Monk-Brewmaster','Warrior-Protection','DemonHunter-Vengeance','Paladin-Protection','Druid-Guardian','Rogue-Outlaw'}
D=C.defaultdict(lambda:C.defaultdict(list)); B=C.defaultdict(list); hits=0; O=C.Counter()
def near(L,t,tol):
    L=[c for c in L if abs(c[0]-t)<=tol]; return min(L,key=lambda c:abs(c[0]-t)) if L else None
for run,k in K.items():
    r=refs[run]; print('##',run)
    pos={g:[(c[0],c[4]/100,c[5]/100) for c in k['casts'] if c[1]==g and c[4] is not None] for g in k['pl']}
    for (aid,ai),ev in A[run].items():
        u=r['U'].get((aid,ai)) or r['U'].get((aid,0))
        ap=[(e[0],e[6]/100,e[7]/100) for e in u['ev'] if e[6] is not None] if u else []
        P=[(t,ty) for t,ty,s in ev if s==1240280]; hits+=sum(1 for h in (u['hit'] if u else []) if h[4]==1240280)
        for t,ty,s in ev:
            if s!=1241463 or ty!='cast': continue
            b=next((p for p,q in P if q=='begincast' and 0<p-t<9),None); l=next((p for p,q in P if q=='cast' and 0<p-t<12),None)
            tombs=[(min(e[0] for e in v['ev']),max(e[0] for e in v['ev']),[(e[6]/100,e[7]/100) for e in v['ev'] if e[6] is not None][:1]) for q,v in r['U'].items() if v['name']=='Glacial Tomb' and v['ev'] and t-1<min(e[0] for e in v['ev'])<t+15]
            print(f"{run} Avatar {ai} tomb {t:.0f}",'Pulverize begins +%.1f lands +%.1f'%(b-t,l-t) if l and b else 'no Pulverize','tombs struck',len(tombs))
            if len(ap)==0: continue
            left=list(tombs); rows=[]
            for g,(spec,role) in k['pl'].items():
                w=lambda T,tol=1.5:(lambda m,a:None if not m or not a else round(((m[1]-a[1])**2+(m[2]-a[2])**2)**.5,1))(near(pos[g],T,tol),near(ap,T,2))
                me=near(pos[g],t+1,2.5); mine=None
                if me:
                    c=[x for x in left if x[2] and ((x[2][0][0]-me[1])**2+(x[2][0][1]-me[2])**2)**.5<3]
                    if c: mine=min(c,key=lambda x:((x[2][0][0]-me[1])**2+(x[2][0][1]-me[2])**2)); left.remove(mine)
                rr='tank' if role=='tank' else 'healer' if role=='healer' else 'melee' if spec in MEL else 'ranged'
                rows.append((rr,spec,w(t-2),w(t),w(b) if b else None,w(l) if l else None,round(mine[1]-t,1) if mine else None,len([1 for h in u['hit'] if t<h[0]<t+14 and h[4]==1240280])))
            for x in sorted(rows,key=lambda x:(x[6] is None,x[6])): print('   %-6s %-22s yd at -2 s %s, as the tomb lands %s, Pulverize begins %s, lands %s | tomb gone after %s'%x[:7])
            for x in rows:
                kind='pulverize' if l else 'none'
                if x[3] is not None: D[kind,x[0]]['tomb'].append(x[3])
                if x[4] is not None: D[kind,x[0]]['begin'].append(x[4])
                if x[5] is not None: D[kind,x[0]]['land'].append(x[5])
                if x[6] is not None: D[kind,x[0]]['gone'].append(x[6]); 
                if l and x[6] is not None and x[3] is not None: B['in' if x[3]<13 else 'out',x[0]].append(x[6])
print('Pulverize hits',hits)
for k,v in sorted(D.items()): print(k,{q:(len(L),'median',round(S.median(L),1),'below 13 yd',sum(x<13 for x in L)) if q!='gone' else (len(L),'median s',round(S.median(L),1),'max',max(L)) for q,L in v.items()})
for k,v in sorted(B.items()): print('tomb landed',k,'gone after',sorted(v))
