# Health of the tank at each Purifying Brew and Celestial Infusion, and Elixir of Determination's absorbs a second from 36 s to 130 s or death: python3 health.py NAME ...
import sys,json,statistics as S
from aut import keys
for dbs in sys.argv[1:]:
    V={119582:[],1241059:[]}; ab=0; pc=[]; T=0; tick=[]
    for db in dbs.split('+'):
        for d,inst,st,ru,g,M,k in keys(db):
            e=k or st+130000; T+=(e-st-36000)/1e3; a=0
            for t,y,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",(ru,g,st+36000,e)):
                s=json.loads(p).get('spell')
                if s in V: V[s].append(d.execute('select 100.0*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()[0])
            for x, in d.execute('select absorbs from damage_taken where run_id=? and guid=? and t between ? and ?',(ru,g,st+36000,e)):
                for q in (x or '').split(','):
                    if q and q.split(':')[0]=='455179': a+=int(q.split(':')[1])
            ab+=a; pc.append(round(a/((e-st-36000)/1e3)/1e3,1))
    print(dbs,'| Purifying Brew n',len(V[119582]),'median health',round(S.median(V[119582])),'over 85%%: %.2f'%(sum(x>85 for x in V[119582])/len(V[119582])),'| Celestial Infusion n',len(V[1241059]),'median',round(S.median(V[1241059])),'over 85%%: %.2f'%(sum(x>85 for x in V[1241059])/len(V[1241059])),'| Elixir k/s %.1f'%(ab/T/1e3),'per key',pc)
