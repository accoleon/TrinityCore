"""fin.py DB...: per ridge key, from the start to 15 s before the first blow on the Avatar of Determination: seconds the Rogue strikes, its finishers and attacks that build, damage a second, and the party's; then the burst windows of that time."""
from stats import *
for db in sys.argv[1:]:
    P=[]
    for S in oload(db):
        av=next((x[0] for x in S['dmg'] if x[3] in (S.get('av') or AV)),None) if 0 else None
        d=sqlite3.connect(f'file:{db}?mode=ro',uri=True);E={e for (e,) in d.execute("select entry from unit where name='Avatar of Determination'")}
        av=next((x[0] for x in S['dmg'] if x[3] in E),None)
        if not av or av>450: continue
        hi=av-15;act={int(x[0]) for x in S['dmg'] if x[1]==S['g'] and x[0]<hi};n=len(act)
        if not n: print(S['run'],'no strike before',round(av)); continue
        rs=rows(S,0,0,hi);fin=sum(r[1] in FIN for r in rs);gen=sum(r[1] in GEN for r in rs)
        rd=sum(x[5] for x in S['dmg'] if x[1]==S['g'] and x[0]<hi)/1e6;pd={int(x[0]) for x in S['dmg'] if x[0]<hi};al=sum(x[5] for x in S['dmg'] if x[0]<hi)/1e6
        P.append((fin/n*60,gen/n*60,rd/n,al/len(pd),av,len(pd)))
        print(os.path.basename(db),S['run'],f"Avatar {av:.0f} | Rogue strikes {n} s finishers a minute {fin/n*60:.1f} builders {gen/n*60:.1f} {rd/n:.2f} M/s | party fights {len(pd)} s {al:.0f} M {al/len(pd):.2f} M/s |",[(p['window'],p['result'],round(w)) for w,p in S['win'] if w<av+30 and p['result']!='passed'])
    print('## median',[round(st.median(x[i] for x in P),2) for i in range(6)])
