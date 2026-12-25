from split import *
import statistics as st
O=pickle.load(open("/tmp/ng/nk.pk","rb")); run="24460440"; spec="Warlock-Demonology"; R=refside(run,hi=1255); N=R['names']; S=set(R['members'].values())
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")); r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r
print('Abyssal Dominion / tyrant casts, log:',[(round(c[0]),nm(c[2],N)) for c in R['casts'] if R['members'][c[1]]==spec and nm(c[2],N) in('Abyssal Dominion','Summon Demonic Tyrant','Grimoire: Imp Lord','Demonic Strength','Grimoire: Fel Ravager')][:14],'stack',stack0(R['hits']))
for lab,o in[('log',R)]+[(o['label'],o) for o in O if set(o['members'].values())==S]:
    m=next(x for x,s in o['members'].items() if s==spec)
    if lab!='log': print(lab,'stack',stack0(o['hits']),[(round(c[0]),nm(c[2],N)) for c in o['casts'] if c[1]==m and nm(c[2],N) in('Abyssal Dominion','Summon Demonic Tyrant')])
for name in('Mind Sear','Shadow Nova','Dreadbite','Burning Cleave','Isolated Implosion'):
    print(name)
    for lab,os in(('log',[R]),('ours',[o for o in O if set(o['members'].values())==S])):
        B=defaultdict(list); L=Counter()
        for o in os:
            m=next(x for x,s in o['members'].items() if s==spec); g=[]
            for h in o['hits']:
                if h[1]!=m or nm(h[2],N)!=name: continue
                if g and h[0]-g[-1][0]<.1 and h[5] not in {x[5] for x in g[-1][1]}: g[-1][1].append(h)
                else: g.append((h[0],[h]))
            # damage per second of the spell and swings
            for t,hs in g:
                nc=[h[3] for h in hs if not h[6]]
                k=min(len(hs)//4*4,16)
                if nc: B[k].append(st.median(nc)/1e3)
                L[k]+=1
        print('  ',lab,{f"{k}-{k+3}":f"swings {L[k]} median nc {st.median(v):.1f}" for k,v in sorted(B.items())})
