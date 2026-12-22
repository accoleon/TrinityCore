# for each wind death: position when the wind phase opened, cycle number, whether the phase row before it was off/cycle start (area empty), recovery flag of the last entry row,
# seconds since the party's last death before it and since its last recovery row, other members already in the area, tank inside?
import sqlite3,json,sys,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=int(sys.argv[2]); nm=dict(c.execute('select guid,name from bot'))
kill=c.execute("select t,guid from event where run_id=? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1252825 and json_extract(payload,'$.killed') order by t",(R,)).fetchall()
S=collections.Counter()
for t,g in kill:
    s=nm[g][-2:]; G=[a for a,n in nm.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=','.join(map(str,G))
    ph=c.execute(f"select t,json_extract(payload,'$.result'),json_extract(payload,'$.cycle') from event where run_id=? and guid in({q}) and feature='shelter' and type='phase' and t<=? order by t desc,id desc limit 6",(R,t)).fetchall()
    seek=[p for p in ph if p[1]=='seek'][0]; prev=[p for p in ph if p[0]<seek[0]]
    e=c.execute(f"select t,payload from event where run_id=? and guid=? and feature='shelter' and type='entry' and t<=? order by t desc limit 1",(R,g,t)).fetchone(); eq=json.loads(e[1]) if e else {}
    dead=[(round((seek[0]-a)/1000),nm[b][:4]) for a,b in c.execute(f"select t,guid from event where run_id=? and guid in({q}) and feature='death' and type='died' and t<? and t>?",(R,seek[0],seek[0]-400000))]
    rec=c.execute(f"select t,type,substr(payload,1,150) from event where run_id=? and guid in({q}) and feature='recovery' and t<=? order by t desc limit 1",(R,seek[0])).fetchone()
    pos=[]
    for a in G:
        r=c.execute("select x,y,t from event where run_id=? and guid=? and x is not null and t<=? order by t desc limit 1",(R,a,seek[0]+300)).fetchone()
        if r: pos.append(f"{nm[a][:4]}({r[0]:.0f},{r[1]:.0f})")
    print(nm[g][:4]+s,'cycle',seek[2],'prev',[(p[1],round((seek[0]-p[0])/1000)) for p in prev[:2]],'| entry',eq.get('result'),eq.get('why'),'recovery',eq.get('recovery'),e and round((seek[0]-e[0])/1000),'s | deaths before',dead[-6:],'| rec',rec and (round((seek[0]-rec[0])/1000),rec[1],rec[2][60:150]),'|',' '.join(pos))
