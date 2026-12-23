import sqlite3,json,sys,pickle
con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/%s.sqlite?mode=ro&immutable=1'%sys.argv[1],uri=True)
P=[p for p in pickle.load(open(sys.argv[1]+'.pkl','rb')) if p['enc']==3208]
for p in P:
    print('inst',p['inst'],p['res'])
    g=tuple(p['pl']); role={k:v for k,v in p['pl'].items()}
    seen={}
    for t,gu,x,y,pl in con.execute("select t,guid,x,y,payload from event where run_id=2 and t between ? and ? and guid in (%s) and type='order' and payload like '%%1263585%%' order by t"%','.join('?'*len(g)),(p['a'],p['b'],*g)):
        d=json.loads(pl)
        if d.get('kind')!='soak': continue
        if d['state'] in('issued','landed','missed','refused','cancelled'):
            print('  %6.1f %-9s %-6s circle %s side %d dist %.1f land %d %s'%((t-p['a'])/1000,d['state'],role[gu][1],d['cast_id'],d.get('side',0),d.get('distance',0),d.get('land_in_ms',0),d['reason']),round(x,1),round(y,1))
