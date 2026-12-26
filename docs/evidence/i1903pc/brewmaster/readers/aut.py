import sqlite3,collections as C,sys,json
N={119582:'PB',1241059:'CI',115203:'FORT',322101:'EH',121253:'KS',115181:'BoF',205523:'BoK',100780:'TP',100784:'BoK',115399:'BOB',116705:'kick',322109:'ToD',119381:'SWEEP',109132:'roll',115008:'roll',115546:'taunt',132578:'NIU',325153:'EK',123986:'ChiB',19750:'FoL',82326:'HL',85673:'WoG',20473:'HS',633:'LoH',6940:'Sac',432472:'Arm',432459:'Arm',642:'DS',1295247:'POT',6262:'HSTONE'}
def keys(db,route='log-24460440'):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route=? order by instance_id",(route,)).fetchall():
        M={g:s for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}
        g=next(x for x in M if M[x]==268)
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(ru,g,st,st+130000)).fetchone()[0]
        yield d,inst,st,ru,g,M,k
if __name__=='__main__':
    for db in sys.argv[1:]:
        for d,inst,st,ru,g,M,k in keys(db):
            if not k: continue
            pal=next(x for x in M if M[x]==65)
            print(f'##### {db} {inst} dead {(k-st)/1000:.1f}')
            pool=None
            for s in range(-10,1):
                a,b=k+s*1000-999,k+s*1000+1
                h=d.execute('select hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,a)).fetchone()
                sw=d.execute("select outcome,original,health_removed,staggered,absorbed,front,dodge_pct,(select name from unit where id=source) from damage_taken where run_id=? and guid=? and kind='melee' and t between ? and ?",(ru,g,a,b)).fetchall()
                L=[x for x in sw if x[1]]
                tk=d.execute("select sum(original),sum(health_removed) from damage_taken where run_id=? and guid=? and spell=124255 and t between ? and ?",(ru,g,a,b)).fetchone()
                ot=d.execute("select spell,sum(health_removed) from damage_taken where run_id=? and guid=? and spell not in(0,124255) and t between ? and ? group by 1",(ru,g,a,b)).fetchall()
                he=d.execute("select spell,sum(effective) from heal_done where run_id=? and target=(select id from unit where low=? and entry=0 limit 1) and t between ? and ? group by 1 having sum(effective)>20000",(ru,g,a,b)).fetchall()
                cs=[(N.get(json.loads(p).get('spell'),json.loads(p).get('spell'))) for p, in d.execute("select payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t",(ru,g,a,b))]
                cp=[(N.get(json.loads(p).get('spell'),json.loads(p).get('spell'))) for p, in d.execute("select payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t",(ru,pal,a,b))]
                pb=[tuple(round(json.loads(p)[q]/1e3) for q in('pool_before','pool_after')) for p, in d.execute("select payload from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ?",(ru,g,a,b))]
                print(f"{s:4} hp {100*h[0]/h[1]:3.0f} sw {len(L)}/{len(sw)} behind {sum(1 for x in sw if x[5]==0)} orig {sum(x[1] for x in L)/1e3:5.0f} stag {sum(x[3] or 0 for x in L)/1e3:5.0f} hit {sum(x[2] for x in L)/1e3:4.0f} | tick {(tk[0] or 0)/1e3:4.0f}->{(tk[1] or 0)/1e3:4.0f} | oth {[(a,round(b/1e3)) for a,b in ot if b]} | heal {[(N.get(a,a),round(b/1e3)) for a,b in he]} | {cs} PB{pb} | pal {cp}")
