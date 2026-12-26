"""held.py NAME=DB ...: casts nobody was ordered to interrupt, and how many refusals (`conflict`) were of a member held for a not yet begun cast of the same caster."""
import sqlite3,json,sys,collections as C
for a in sys.argv[1:]:
    tag,p=a.split('=')
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    held={};n=same=allu=0;ex=C.Counter()
    for ty,pl in d.execute("select type,payload from event_row where feature='controller' and type in('order','kick_unassigned') order by id"):
        j=json.loads(pl)
        if ty=='order':
            if j['kind']!='kick': continue
            if j['state'] in('issued','accepted'): held[j['bot']]=(j['target_guid'],j['spell'])
            else: held.pop(j['bot'],None)
            continue
        allu+=1
        for w in j['why'].split(','):
            b,_,r=w.partition(':')
            if r=='conflict':
                n+=1
                if held.get(b,(0,0))[0]==j['caster_guid']: same+=1; ex[j['spell'],'held for',held[b][1]]+=1
    print(tag,'casts without an order',allu,'| refused as conflict',n,'| of them held for another cast of the same caster',same,dict(ex))
