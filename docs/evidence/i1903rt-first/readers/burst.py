"""burst.py DB...: in the first gather of every 24460440 key: blocked sight, the controller's burst windows and each burst order's life. usage: python3 burst.py a.sqlite"""
import sqlite3,sys,json,collections as C,os
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st,lv in d.execute("select id,instance_id,started_ms,level from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        print('==',os.path.basename(p)[:2],k,f'+{lv}'); O=C.OrderedDict()
        for t,g,ty,pl in d.execute(f"select t,guid,type,payload from event_row where run_id=? and guid in({','.join(map(str,sp))}) and t between ? and ? and (type in('sight_blocked','burst_window') or (type='order' and payload like '%\"kind\":\"burst\"%')) order by t",(rn,st+30000,st+75000)):
            j=json.loads(pl); s=round((t-st)/1000,1)
            if ty=='sight_blocked': print('  ',s,sp[g],'SIGHT BLOCKED',j['unit'],'->',j['next'])
            elif ty=='burst_window': print('  ',s,'window',{x:(round(y,2) if isinstance(y,float) else y) for x,y in j.items() if x in('result','window','at_tank','fighting','undrawn','soon','late_ms','stood_ms','pack','early','opening','why','held','ttk_s')})
            else:
                O.setdefault((sp[g],j['order_id']),[j.get('spell_name') or j.get('spell') or j.get('action')]).append(f"{s} {j['state']}{(' '+j['reason']) if j.get('reason') else ''}")
        for (g,o),v in O.items(): print('     ',g,v[0],' | '.join(v[1:]))
