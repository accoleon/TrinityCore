import sqlite3,json,sys,collections
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903jv/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
for L in 'bcd':
    n=collections.Counter(); seen=set(); out=[]
    for i,run,a,b in c.execute("select id,run_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
        nm={g:x for g,x in c.execute('select guid,name from encounter_player where encounter=?',(i,))}; s=next(iter(nm.values()))[-2:]
        if s[0]!=L or s in seen or s[1]>'l': continue
        seen.add(s); g=next(k for k,v in nm.items() if v.startswith('Tufl'))
        for t,p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='metrics' and type='aura'",(run,g,a,b)):
            d=json.loads(p)
            if d['spell']==5487 and d['what']=='apply': out.append((s,round((t-a)/1000)))
        dd=[round((t-a)/1000) for t,p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken'",(run,g,a,b)) if json.loads(p).get('killed')]
        if dd: n['Feral deaths']+=len(dd); print(L,s,'Feral died',dd)
    print(L,'Bear Form',len(out),'casts',collections.Counter(min((9,30.3,49,70.4,89,110.5,129,150.6,169,190.7,209.5,230.8,249.6),key=lambda w:abs(w+2-t)) for s,t in out))
