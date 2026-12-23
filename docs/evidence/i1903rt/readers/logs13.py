"""logs13.py: single-target casts of the damage dealers in the stored logs of +21 and up, by the enemy cast at, over an even share of the enemies alive then (3 or more)"""
import pickle,glob,collections as C,statistics as st,json
D='/home/accoleon/wowmidnight-runtime/evidence/i1903rp/'
BOSS={241812,244100,246404}
TANK={'Blood','Protection','Vengeance','Guardian','Brewmaster'};HEAL={'Holy','Restoration','Discipline','Preservation','Mistweaver'}
tot=C.defaultdict(lambda:[0,0.0]); out=[]
for f in sorted(glob.glob(D+'log-*.pkl')):
    L=pickle.load(open(f,'rb')); act=L['actors']; sp=L['spec']; a=L['a']
    ent=lambda i:act.get(i,{}).get('gameID',0)
    own={i:x.get('petOwner') for i,x in act.items() if x.get('petOwner')}
    life={};dead={}
    for e in L['ev']['DamageDone']:
        t=e.get('targetID')
        if t in sp or t in own or e.get('type')!='damage' or not ent(t): continue
        k=(t,e.get('targetInstance',0)); x=e['timestamp']; v=life.setdefault(k,[x,x]); v[1]=x
        if e.get('overkill'): dead[k]=x
    for k in life:
        if k in dead: life[k][1]=dead[k]
    ob=C.defaultdict(lambda:[0,0.0]); L2=[(v[0],v[1],k) for k,v in life.items() if k in dead and ent(k[0]) not in BOSS]
    boss=[v for k,v in life.items() if ent(k[0]) in BOSS]
    lifeof=C.defaultdict(list)
    for k,v in life.items():
        if ent(k[0]) in(248666,245567) and k in dead: lifeof[ent(k[0])].append((v[1]-v[0])/1000)
    for e in L['ev']['Casts']:
        s=sp.get(e.get('sourceID'))
        if e.get('type')!='cast' or not s or s in TANK or s in HEAL: continue
        t=e['timestamp']; k=(e.get('targetID'),e.get('targetInstance',0))
        if k not in dead or ent(k[0]) in BOSS or any(b[0]<=t<=b[1] for b in boss): continue
        al=[x[2] for x in L2 if x[0]<=t<=x[1] and ent(x[2][0]) not in(248666,245567)]
        if k not in al or len(al)<3: continue
        ob[ent(k[0])][0]+=1; tot[ent(k[0])][0]+=1
        for h in al: ob[ent(h[0])][1]+=1/len(al); tot[ent(h[0])][1]+=1/len(al)
    f2=lambda e:'%.1f(%d)'%(ob[e][0]/ob[e][1],ob[e][1]) if ob[e][1]>=3 else '-'
    print(L['lv'],L['code'][:6],[s for s in sp.values()],'Spirit',f2(245855),'Totemcaller',f2(245143),'Warbringer',f2(245146),'Squall',f2(250478),'Rumbler',f2(241911),'| totem life %.1f n %d, effigy %.1f n %d'%(st.median(lifeof[248666] or [0]),len(lifeof[248666]),st.median(lifeof[245567] or [0]),len(lifeof[245567])))
print('all',' '.join('%d:%.2f(%d)'%(q,o/v,v) for q,(o,v) in sorted(tot.items(),key=lambda x:-x[1][1]) if v>20))
