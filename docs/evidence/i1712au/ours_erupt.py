"""Our Unholy erupts by trigger: count/min, median amount, ratio to the last plague tick on the target.
Usage: ours_erupt.py DB ENC[,ENC]"""
import sqlite3,sys,json,collections,statistics as st
db=sqlite3.connect(f'file:{sys.argv[1]}?immutable=1',uri=True)
TR={55090:'SS',433895:'VS',1277016:'PutStrike',390220:'PutExpl',458128:'Scythe',212739:'Epid'}
rows=collections.defaultdict(list); ptime=0
for e in map(int,sys.argv[2].split(',')):
    o,c=db.execute('select opened_ms,ended_ms from encounter where id=?',(e,)).fetchone()
    for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=252',(e,)):
        ptime+=(c-o)/1000
        ev=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event where guid=? and t between ? and ? and feature='damage' and type='done' order by t",(g,o,c))]
        last={}
        for i,(t,p) in enumerate(ev):
            a=p.get('spell');tg=p.get('target_guid')
            if a in(191587,1240996): last[(tg,a)]=p['amount']
            if a in(1241167,1241171):
                pl=191587 if a==1241167 else 1240996
                trig=sorted({TR[q['spell']] for t2,q in ev[max(0,i-40):i+40] if abs(t2-t)<=60 and q.get('spell') in TR and q.get('target_guid')==tg})
                rows[(a,tuple(trig) or ('other',))].append((p['amount'],last.get((tg,pl))))
for k,v in sorted(rows.items()):
    r=[a/b for a,b in v if b]
    tot=sum(a for a,_ in v)
    print(k,'n %d  %.1f/min  %.2f k/s  median %.1fk mean %.1fk  ratio-to-tick median %.2f'%(len(v),len(v)*60/ptime,tot/ptime/1000,st.median(a for a,_ in v)/1000,st.mean(a for a,_ in v)/1000,st.median(r) if r else 0))
