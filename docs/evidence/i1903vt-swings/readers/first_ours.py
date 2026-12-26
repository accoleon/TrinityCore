"""first_ours.py ARCHIVE...: the same of ours, per key; second 0 = the first blow of a member on the boss."""
import sys, sqlite3, collections, json
B={241812:"Hoardmonger",244100:"Sentinel",246404:"Nalorakk"}
S={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety',62:'Arcane',104:'Guardian',264:'Restoration'}
P=T10=TB=0; K=0
for a in sys.argv[1:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); u={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    pull=collections.Counter(); sb=collections.Counter(); so=collections.Counter(); allsw=0; k=0
    for kid,inst,st,en in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run order by instance_id').fetchall():
        m={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,))}
        if not m: continue
        k+=1; en=en or st+2000000; gs=','.join(map(str,m)); tk=[g for g,(n,s) in m.items() if s in (250,104)]
        sw=c.execute(f'select t,source,guid,health_removed,absorbed,outcome from damage_taken where guid in ({gs}) and spell=0 and source is not null and t between ? and ? order by t',(st,en)).fetchall()
        oth=[s for s in sw if s[2] not in tk]; allsw+=len(oth)
        for b,name in B.items():
            ids=[i for i,(e,_) in u.items() if e==b]
            q=c.execute(f"select t,guid,spell from damage_done where guid in ({gs}) and target in ({','.join(map(str,ids)) or 0}) and t between ? and ? order by t",(st,en)).fetchall()
            if not q: continue
            z=q[0][0]; P+=1; pull[name]+=1
            f=[s for s in oth if z-1000<=s[0]<=z+10000]; fb=[s for s in f if u[s[1]][0]==b]; T10+=len(f); TB+=len(fb); sb[name]+=len(fb); so[name]+=len(f)
            if f:
                tf=next((t for t,g,_ in q if g in tk),None)
                print(f"{a[2:4]} {m[tk[0]][0][-2:]} {name} at {(z-st)/1000:.1f}: first blow {S.get(m[q[0][1]][1])} spell {q[0][2]}, tank's {'+%.1f'%((tf-z)/1000) if tf else None};",[(round((s[0]-z)/1000,1),u[s[1]][1],S.get(m[s[2]][1]),(s[3] or 0)+(s[4] or 0)) for s in f][:7])
    K+=k; print('==',a[2:4],'keys',k,'pulls',dict(pull),'boss swings on others',dict(sb),'any swings',dict(so),'| swings on others in whole keys',allsw,f'{allsw/k:.1f} a key')
print('keys',K,'pulls',P,'swings on others 0-10 s',T10,'of the boss',TB)
