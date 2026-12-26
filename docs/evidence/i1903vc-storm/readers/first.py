"""first.py ARCHIVE..: the first gather of route blood per key: draws (second of each leg), creatures in combat with the party at 60/75/85 s, the tank's damage taken and the party's dealt from 40 to 85 s, deaths before 130 s."""
import sys,sqlite3,json
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for k,run,ins,a,route in c.execute('select id,run_id,instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
        if route!='blood': continue
        M={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))};G=','.join(map(str,M));tk=next(g for g,m in M.items() if m[1]==250)
        q=lambda s,*x:c.execute(s,x).fetchall()
        dr=[round((t-a)/1000) for t, in q(f"select t from event_row where run_id=? and guid=? and type='chain' and json_extract(payload,'$.result')='draw' and t between ? and ? order by t",run,tk,a,a+130000)]
        cr=[q('select count(distinct unit) from creature_combat where run_id=? and instance_id=? and begin_ms<=? and ifnull(end_ms,9e15)>?',run,ins,a+s*1000,a+s*1000)[0][0] for s in(40,60,75,85)]
        tkn=q('select sum(health_removed)/1e6,sum(absorbed)/1e6 from damage_taken where run_id=? and guid=? and t between ? and ?',run,tk,a+40000,a+85000)[0]
        try: dl=q(f'select sum(amount)/45e6 from damage_done where run_id=? and guid in ({G}) and t between ? and ?',run,a+40000,a+85000)[0][0] or 0
        except Exception as e: dl=-1
        lh=[(round((t-a)/1000),x) for t,x in q(f"select t,spell from cast where run_id=? and guid in ({G}) and spell in (32182,2825,55233,48792,49028) and t between ? and ? order by t",run,a,a+100000)] if q("select 1 from sqlite_master where name='cast'") else ''
        d=q(f"select count(*) from event_row where run_id=? and guid in ({G}) and feature='death' and type='died' and t between ? and ?",run,a,a+130000)[0][0]
        print(f.split('/')[-1][:6],M[tk][0][-2:],'draws',dr,'creatures 40/60/75/85',cr,f'tank took {tkn[0] or 0:.1f}+{tkn[1] or 0:.1f}a M dealt {dl:.2f} M/s deaths {d}',lh)
