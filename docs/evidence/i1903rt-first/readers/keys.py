"""keys.py DB...: every key of the route log-24460440, first gather: deaths, last creature dead, damage done by second, first burst casts, swings and blows on the healer. usage: python3 keys.py a.sqlite b.sqlite"""
import sqlite3,sys,json,collections as C,os
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
FIRST={365350:'Surge',321507:'TotM',121471:'Blades',185313:'Dance',280719:'SecTech',265187:'Tyrant',80353:'Warp',31884:'AvWrath',31821:'AuraM',132578:'Niuzao',115203:'Fort',1241059:'Celest',642:'DivSh',6940:'Sac',633:'LoH',104773:'Resolve',31224:'Cloak',108416:'DarkP',5277:'Evas'}
print('key | level | deaths to 150 s | last creature of the gather dead | M done by 50,60,70,80,90,100,110 s | by player 40-110 s | alive 60,80,100,110 | first casts')
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st,lv in d.execute("select id,instance_id,started_ms,level from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        S=lambda t:(t-st)/1000
        de=[f"{S(t):.0f} {sp[g]}" for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed>0 and t between ? and ? order by t',(rn,i,st,st+150000)) if g in sp]
        cc=d.execute('select unit,begin_ms,end_ms,end_hp from creature_combat where run_id=? and instance_id=? and begin_ms<?',(rn,i,st+60000)).fetchall()
        big=[(S(b),S(e) if e else 999,h) for u,b,e,h in cc if un.get(u) not in('Timid Treehopper','Past Self','Snake')]
        dd=d.execute('select t,guid,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(rn,i,st,st+130000)).fetchall()
        cum=[round(sum(a or 0 for t,g,a in dd if S(t)<x)/1e6) for x in(50,60,70,80,90,100,110)]
        by=C.Counter()
        for t,g,a in dd:
            if 40<=S(t)<110 and g in sp: by[sp[g]]+=a or 0
        fc={}
        for t,g,pl in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='cast_verified' and t between ? and ? order by t",(rn,i,st,st+130000)):
            s=json.loads(pl).get('spell')
            if s in FIRST: fc.setdefault(FIRST[s],[]); fc[FIRST[s]].append(round(S(t)))
        fc={a:[x for n,x in enumerate(v) if n==0 or x>v[n-1]+1] for a,v in fc.items()}
        print(os.path.basename(p)[:2],k,f'+{lv}',de[:6],'%.0f'%max(e for b,e,h in big),cum,{q:round(v/1e6) for q,v in by.most_common()},[sum(b<=x<e for b,e,h in big) for x in(60,80,100,110)],fc)
