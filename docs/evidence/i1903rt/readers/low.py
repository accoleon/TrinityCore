"""low.py: the lower stored keys: the dealers' casts at a Spirit and a Totemcaller over an even share (3 or more alive), what they strike else while a Spirit lives, the Effigy's life, health and casts ended, from the shared cache"""
import sys,collections as C,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903rp'); import refs_lib as R; mc=R.mc
TANK={'Blood','Protection','Vengeance','Guardian','Brewmaster'};HEAL={'Holy','Restoration','Discipline','Preservation','Mistweaver'}
T=C.defaultdict(lambda:[0,0.])
for rid in sys.argv[1:]:
    try:
        r=mc.resolve_ref(rid,R.wc); pl=r.players(); act,_=r.master(); dm=mc.ref_damage_events(r,0,1e9); ca=r.events('Casts')
    except BaseException as x: print(rid,'not cached:',str(x)[:90]); continue
    ent=lambda i:act.get(i,{}).get('gameID',0); own=r.owner(); life={}; dead={}; dmg=C.Counter()
    for e in dm:
        t=e.get('targetID')
        if e['type']!='damage' or t in pl or t in own or not ent(t): continue
        k=(t,e.get('targetInstance',0)); x=e['timestamp']/1000; life.setdefault(k,[x,x])[1]=x; dmg[k]+=e.get('amount',0)
        if e.get('overkill'): dead[k]=x
    ob=C.defaultdict(lambda:[0,0.]); w=C.Counter(); L=[(v[0],v[1],k) for k,v in life.items() if k in dead and ent(k[0]) not in(248666,245567,241812,244100,246404)]
    for e in ca:
        s=e.get('sourceID')
        if e.get('type')!='cast' or s not in pl or pl[s]['spec'].split('-')[-1] in TANK|HEAL: continue
        t=e['timestamp']/1000; k=(e.get('targetID'),e.get('targetInstance',0)); al=[x[2] for x in L if x[0]<=t<=x[1]]
        if k not in al or len(al)<3: continue
        ob[ent(k[0])][0]+=1
        for h in al: ob[ent(h[0])][1]+=1/len(al)
        if any(ent(h[0])==245855 for h in al): w[ent(k[0])]+=1
    ef=[(dead[k]-life[k][0],dmg[k]) for k in dead if ent(k[0])==245567]
    f=lambda e:'%.1f(%d)'%(ob[e][0]/ob[e][1],ob[e][1]) if ob[e][1]>=2 else '-'
    print(rid,r.key if hasattr(r,'key') else '',[p['spec'].split('-')[-1] for p in pl.values()],'Spirit',f(245855),'Totemcaller',f(245143),'Warbringer',f(245146),'Mystic',f(245139),'with a Spirit alive:',w.most_common(4),'effigies: life',[round(a,1) for a,_ in ef],'health',[round(b/1e6,2) for _,b in ef][:3])
