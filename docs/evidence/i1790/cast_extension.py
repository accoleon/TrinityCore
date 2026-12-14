"""Per ranged damage dealer: seconds its landed cast-time casts ran past their cast time (pushback), from face_hold to face_hold_end landed.
usage: python3 -I cast_extension.py <bots-events.sqlite>"""
import sqlite3,json,sys,collections
db=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
R="role='dps' and class in (8,5,7,11) and spec not in (263,103)"
enc={r[0]:(r[1],r[2]) for r in db.execute("select id,opened_ms,ended_ms from encounter")}
ext=collections.Counter(); n=collections.Counter(); big=[]
for e,g,nm in db.execute(f"select encounter,guid,name from encounter_player where {R}").fetchall():
    a,b=enc[e]; start=None
    for t,pl in db.execute("select t,payload from event where guid=? and type='cast' and t between ? and ? and (payload like '%\"what\":\"face_hold\"%' or payload like '%face_hold_end%') order by t",(g,a,b)):
        pl=json.loads(pl)
        if pl['what']=='face_hold': start=(t,pl.get('cast_ms',0),pl['spell'])
        elif start and pl.get('outcome')=='landed' and pl['spell']==start[2]:
            d=t-start[0]-start[1]; ext[nm]+=max(d,0)/1000; n[nm]+=1
            if d>800: big.append((e,nm,round((start[0]-a)/1000,1),start[2],start[1],t-start[0]))
            start=None
print({k:(round(v,1),n[k]) for k,v in ext.items()}); print(len(big)); print(big[:15])
