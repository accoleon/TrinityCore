# Out-of-range cast refusals per target of the 11 ranged damage dealers of the wing 1 roster in one encounter.
# usage: python3 -I amani_refusals.py <bots-events.sqlite> <encounter id> <roster suffix>
import sqlite3,json,collections,sys
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); enc=int(sys.argv[2]); suf=sys.argv[3]
names=['Argyll','Kozal','Yves','Joel','Sarsam','Hrdruid','Wgdruid','Wgmage','Keelor','Kevyn','Gregory']
t0,t1=db.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
tot=collections.Counter()
for n in names:
    g=db.execute('select guid from bot where name=?',(n+suf,)).fetchone()[0]
    for (p,) in db.execute("select payload from event where guid=? and feature='rotation' and type='cast_refused' and t between ? and ?",(g,t0,t1)):
        p=json.loads(p)
        if p.get('result')=='SPELL_FAILED_OUT_OF_RANGE': tot[p.get('target')]+=1
print(dict(tot), 'total', sum(tot.values()))
