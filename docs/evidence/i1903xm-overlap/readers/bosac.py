import sys,sqlite3
from statistics import median
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:/home/accoleon/wowmidnight-runtime/i1903xm-work/{f}.sqlite?mode=ro',uri=True); R=[]
    for k,run,st in c.execute('select id,run_id,started_ms from keystone_run').fetchall():
        mem={g:s for g,s in c.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        h=[g for g,s in mem.items() if s==65]
        for t,g,ca in c.execute(f"select t,guid,caster from member_aura where run_id=? and spell=6940 and what=0 and guid in ({','.join(map(str,mem))}) and t between ? and ?",(run,st,st+420000)).fetchall():
            if g in h: continue
            H=h[0]
            sm=[100*a/b for a,b in c.execute('select hp,max_hp from member_sample where guid=? and t between ? and ?',(H,t-1000,t+12000)) if b]
            tm=[100*a/b for a,b in c.execute('select hp,max_hp from member_sample where guid=? and t between ? and ?',(g,t-1500,t)) if b]
            own=c.execute('select sum(damage+absorbed),max(max_hp) from damage_taken where guid=? and t between ? and ? and spell<>6940',(H,t,t+12000)).fetchone()
            ds=c.execute('select count(distinct spell) from damage_taken where guid=? and t between ? and ? and spell in (1238439,1238725)',(H,t,t+12000)).fetchone()[0]
            hd=c.execute('select sum(damage+absorbed) from damage_taken where guid=? and t between ? and ? and spell=6940',(H,t,t+12000)).fetchone()[0] or 0
            if sm: R.append((ds,sm[0],min(sm),100*hd/(own[1] or 1.1e6),tm[-1] if tm else None,mem[g]))
    print(f,'gifts',len(R))
    for d in (0,1,2):
        x=[r for r in R if r[0]==d]
        if x: print('   healer hit by',d,'of the two in the 12 s after:',len(x),'low median',round(median(r[2] for r in x)),'under 30:',sum(r[2]<30 for r in x),'handed % median',round(median(r[3] for r in x)),'max',round(max(r[3] for r in x)),'target hp at gift median',round(median(r[4] for r in x if r[4] is not None)))
