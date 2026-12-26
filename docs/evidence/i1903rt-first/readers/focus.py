"""focus.py DB...: damage on the Spirit of Hunger by player and 10 s in the first gather, its share of each player's damage, the controller's focus rows. usage: python3 focus.py a.sqlite"""
import sqlite3,sys,json,collections as C,os
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
rows=len(sys.argv)>2 and sys.argv[-1]=='rows'
for p in [x for x in sys.argv[1:] if x!='rows']:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st,lv in d.execute("select id,instance_id,started_ms,level from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; S=lambda t:(t-st)/1000
        a=C.Counter(); al=C.Counter(); bin_=C.defaultdict(C.Counter)
        for t,g,u,am in d.execute('select t,guid,target,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(rn,i,st+40000,st+90000)):
            q=sp.get(g); al[q]+=am or 0
            if un.get(u)=='Spirit of Hunger': a[q]+=am or 0; bin_[int(S(t)//10*10)][q]+=am or 0
        print(os.path.basename(p)[:2],k,f'+{lv}','on the Spirit 40-90 s, M (share of own)',{q:f"{a[q]/1e6:.1f} ({100*a[q]/max(1,al[q]):.0f}%)" for q in SP.values()},'by 10 s',{b:round(sum(v.values())/1e6,1) for b,v in sorted(bin_.items())})
        if rows:
            n=C.Counter()
            for t,g,f,ty,pl in d.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type in('stand_focus','strike_order') order by t",(rn,i,st+30000,st+112000)):
                print('   ',round(S(t),1),sp.get(g),ty,pl[:420])
