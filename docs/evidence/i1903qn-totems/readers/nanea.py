#!/usr/bin/env python3
"""Each fight with Loa Speaker Nanea in an archive: its seconds and end, deaths in it by what dealt the blow, each Volatile Totem's life, strikes and
strikers. FILE [-v]. Life and strikes are counted as in i1903qe-totems/readers/factors.py. A fight that ends `yielded` is won."""
import sys,sqlite3,collections as C,statistics as S
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); v='-v' in sys.argv
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
ent={u:(e,n) for u,e,n in d.execute('select id,entry,name from unit')}; who={g:(n,r) for g,n,r in d.execute('select guid,name,role from keystone_member')}
NA=[u for u,(e,_) in ent.items() if e==244889]; V=[u for u,(e,_) in ent.items() if e==272074]; pv=','.join(map(str,V)) or '0'; pn=','.join(map(str,NA)) or '0'
AL=[];AS=[];won=0;flame=[];secs=[];n=0
for k,i,s0,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id',(rn,)).fetchall():
    party=d.execute('select name from keystone_member where keystone_run=? order by guid limit 1',(k,)).fetchone()[0]
    sec=lambda t:(t-s0)/1e3
    K=[(t,who.get(g,('?',))[0],sp,ent.get(s,(0,'?'))[1]) for t,g,sp,s in d.execute('select t,guid,spell,source from damage_taken where run_id=? and instance_id=? and killed=1 order by t',(rn,i))]
    cc=d.execute(f'select begin_ms,end_ms,end_by,begin_hp,end_hp,max_hp from creature_combat where run_id=? and instance_id=? and unit in ({pn}) order by begin_ms',(rn,i)).fetchall()
    last=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0] or s0
    print(i,rt,party,'watched to %.0f s'%sec(last),'deaths outside her fights',[(round(sec(t)),n_,sp,src) for t,n_,sp,src in K if not any(b-1000<=t<=(e or last)+3000 for b,e,*_ in cc)])
    F=C.defaultdict(list);D=C.defaultdict(list)
    for t,s in d.execute('select t,source from damage_taken where run_id=? and instance_id=? and spell=1309931 order by t',(rn,i)): F[s].append(t)
    for t,g,u,am in d.execute(f'select t,guid,target,amount from damage_done where run_id=? and instance_id=? and amount>0 and target in ({pv}) order by t',(rn,i)): D[u].append((t,g,am))
    smp=dict(d.execute(f'select unit,min(t) from creature_sample where run_id=? and instance_id=? and unit in ({pv}) group by 1',(rn,i)))
    for b,e,by,h0,h1,mx in cc:
        n+=1; end=e or last; dead=[(round(sec(t)),n_,sp,src) for t,n_,sp,src in K if b-1000<=t<=end+3000]; won+=by=='yielded'; flame.append(sum(z[2]==1309931 for z in dead)); rows=[]
        if by=='yielded': secs.append((end-b)/1e3)
        for u in set(F)|set(D)|set(smp):
            c=[z[0] for z in D.get(u,[])]+([smp[u]] if u in smp else [])+([F[u][0]-2500] if u in F else []); st=min(c)
            if not b-1000<=st<=end: continue
            life=(D[u][-1][0]-st)/1e3 if u in D else None; hit=C.Counter()
            for _,g,am in D.get(u,[]): hit[who.get(g,('?',))[0]]+=am
            rows.append((sec(st),u,life,len(F.get(u,[])),(D[u][0][0]-st)/1e3 if u in D else None,{q:round(x/1e3) for q,x in hit.most_common(4)}))
            if life is not None: AL.append(life)
            AS.append(len(F.get(u,[])))
        rows.sort(key=lambda r:r[:2])
        print('   fight %.0f to %.0f = %.0f s'%(sec(b),sec(end),(end-b)/1e3),'ends',by,'health %.0f%%'%(100*(h1 or 0)/(mx or 1)),'deaths',dead,'totems',len(rows),'life',[r[2] and round(r[2],1) for r in rows],'strikes',[r[3] for r in rows])
        if v:
            for r in rows: print('     at %.0f life %s first hit %s strikes %d by %s'%(r[0],r[2] and round(r[2],1),r[4] and round(r[4],1),r[3],r[5]))
print('fights',n,'won',won,'won in s',[round(x) for x in secs],'without a death by Volatile Flames',sum(not f for f in flame),'deaths by them',sum(flame))
if AL: print('totems',len(AS),'life median %.2f (log 5.33)'%S.median(AL),'strikes a totem mean %.1f (log 8.6) median %.1f (log 10)'%(S.mean(AS),S.median(AS)))
