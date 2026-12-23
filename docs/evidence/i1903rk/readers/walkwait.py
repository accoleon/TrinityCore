"""walkwait.py set: from the Sentinel's end to Loa Speaker Nanea's pull and from her end to Nalorakk, seconds out of the pulls' fights the tank walked (over 1 yd/s) and stood; healer mana lowest and at her pull."""
from lib import *
import sys
db=con(sys.argv[1])
for k,inst in KEYS.items():
    pl=players(db,inst); es=encs(db,inst); se=[x for x in es if 'Sentinel' in x[1] and x[4]=='kill']; na=[x for x in es if 'Nalorakk' in x[1]]
    if not se: continue
    o=se[-1][3]; end=na[0][2] if na else o+500000; tk=[g for g,q in pl.items() if q=='Blood'][0]; P=pos(db,tk,o-3000,end+3000)
    ev=[]
    for t,ty,p in db.execute("select t,type,payload from event where run_id=2 and guid=? and subsystem='Group' and feature='pull' and type in ('pull','leftover','route_pull') and t between ? and ? order by t",(tk,o,end)):
        d=json.loads(p); r=d.get('result')
        if ty=='route_pull': ev.append((t,'pull',d['route_pull']))
        elif ty=='pull' and r=='pulling' and d.get('entry')==244889: ev.append((t,'pull',34))
        elif ty=='leftover' and r in('walk_on',): ev.append((t,'left',0))
    print('==',sys.argv[1],k)
    # gaps: fight ends as the last creature in run.Pack dies = lead.regroup out of combat after it: taken from 'regroup' rows' in_combat
    C=[(t,json.loads(p).get('in_combat')) for t,p in db.execute("select t,payload from event where run_id=2 and guid=? and type='regroup' and t between ? and ? order by t",(tk,o,end))]
    pulls=[(t,n) for t,w,n in ev if w=='pull']; prev=o; seen=set()
    for t,n in pulls:
        if n in seen or n==33 or n==31: continue
        seen.add(n)
        u=max([x for x,c in C if c and x<=t],default=prev); a=[x for x,c in C if c is False and u<=x<=t]; s=a[0] if a else None
        if s is None and n!=30: prev=t+15000; continue
        if n==30: s=o
        w=st=0
        for i in range(int((t-s)/500)):
            x=at(P,s+i*500); y=at(P,s+i*500+500); v=math.dist(x,y)*2
            if v>1: w+=.5
            else: st+=.5
        print('  before pull %d: %.0f s from +%.0f (walked %.0f, stood %.0f)'%(n,(t-s)/1000,(s-o)/1000,w,st)); prev=t+15000
    M=[json.loads(p).get('healer_mana_pct') for t,p in db.execute("select t,payload from event where run_id=2 and guid=? and type='leftover' and t between ? and ?",(tk,o,end))]; M=[m for m in M if m is not None]
    print('  healer mana lowest %.0f%%'%min(M))
