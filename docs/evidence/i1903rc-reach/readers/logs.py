"""The logged +20 keys: each member's distance to its healer in combat, the spells beyond 40 yd (length, health, who left, what brought it back).
usage: uv run --with click python3 logs.py RUN..."""
import sys,math,bisect,collections as C,statistics as S,importlib.machinery,importlib.util
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M)
cache=M.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
base=C.Counter(); rows=[]; ends=C.Counter(); healerdoes=C.Counter()
for run in sys.argv[1:]:
    try:
        R=M.resolve_ref(run,cache); pl=R.players(); H=R.by_role('healer')[0]; T=R.by_role('tank')[0]; P=R.positions(); casts=R.events('Casts','Friendlies',check=False); act,ab=R.master()
    except Exception as x: print(run,'left out:',repr(x)[:90]); continue
    taken=R.events('DamageTaken','Friendlies',check=False)
    hit=sorted({int(R.fs(e['timestamp'])) for e in taken if e.get('targetID') in pl and (act.get(e.get('sourceID')) or {}).get('type')=='NPC'})
    fight=set()
    for t in hit: fight.update(range(t-2,t+3))
    C_=C.defaultdict(list)
    for e in casts:
        if e['type']=='cast' and e.get('sourceID') in pl: C_[e['sourceID']].append((R.fs(e['timestamp']),e['abilityGameID'],e.get('targetID')))
    deaths=[(R.fs(e['timestamp']),e['targetID']) for e in taken if e.get('overkill') and e.get('hitPoints',1)==0 and e.get('targetID') in pl]
    far=C.Counter(); n=C.Counter(); op={}
    for t in sorted(fight)+[10**6]:
        h=R.near(f'{H}.0',t,1.5)
        for g in pl:
            if g==H: continue
            m=R.near(f'{g}.0',t,1.5); d=math.dist(m[1:3],h[1:3]) if m and h and m[4]>0 and h[4]>0 else None
            if d is not None: n[g]+=1; base[g==T,'n']+=1; base[g==T,'far']+=40<d<200; base['30']+=30<d<200
            if d is not None and 40<d<200:
                o=op.setdefault(g,[t,t,100,0,m[1:3],h[1:3]]); o[1]=t; o[2]=min(o[2],100*m[4]/max(1,m[5])); o[3]+=1; far[g]+=1
            elif g in op and t-op[g][1]>2:
                o=op.pop(g); m2=R.near(f'{g}.0',o[1]+1.5,1.5); h2=R.near(f'{H}.0',o[1]+1.5,1.5)
                gm=math.dist(m2[1:3],o[4]) if m2 else 0; gh=math.dist(h2[1:3],o[5]) if h2 else 0
                m0=R.near(f'{g}.0',o[0]-3,1.5); h0=R.near(f'{H}.0',o[0]-3,1.5); lm=math.dist(m0[1:3],o[4]) if m0 else 0; lh=math.dist(h0[1:3],o[5]) if h0 else 0
                rows.append((run,o[0],o[3],pl[g]['spec'],g==T,o[2],'member left' if lm>lh else 'healer left','member closed' if gm>gh else 'healer closed',any(a==g and o[0]<=b<=o[1]+2 for b,a in deaths)))
                for c,a,tg in C_[H]:
                    if o[0]<=c<=o[1]+1: healerdoes[(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a))]+=1
    print(run,'fight %d s'%len(fight),'beyond 40 yd %.2f%%'%(100*sum(far.values())/max(1,sum(n.values()))),{pl[g]['spec']:'%.1f%%'%(100*far[g]/max(1,n[g])) for g in pl if g!=H})
for k in(False,True): print('tank' if k else 'dealers','beyond 40 yd %.2f%% of %d'%(100*base[k,'far']/max(1,base[k,'n']),base[k,'n']))
print('all members %.2f%%, beyond 30 yd %.2f%%'%(100*(base[False,'far']+base[True,'far'])/(base[False,'n']+base[True,'n']),100*base['30']/(base[False,'n']+base[True,'n'])))
L=sorted(r[2] for r in rows); print('spells',len(L),'seconds median %d, 90th percentile %d, longest %d'%(S.median(L),L[int(.9*len(L))],L[-1]),'; lowest health under 60%%: %d, under 30%%: %d; died %d'%(sum(r[5]<60 for r in rows),sum(r[5]<30 for r in rows),sum(r[8] for r in rows)))
print(C.Counter(r[6] for r in rows),C.Counter(r[7] for r in rows)); print('under 60%, who closed',C.Counter(r[7] for r in rows if r[5]<60))
print('casts of the healer during a spell',healerdoes.most_common(25))
print('spells of 8 s and more'); 
for r in rows:
    if r[2]>=8: print('  ',*r)
