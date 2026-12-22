#!/usr/bin/env python3
"""Hearty Bellow 1235125: how far each member of ours is thrown and when it stands within 8 yd of its place again.  usage: knockback.py DB:RUNS"""
import json, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
import hoardlib as h
con,runs=h.connect(sys.argv[1])
for p in h.pulls(con,runs):
    hb={}
    for g,s in p['members'].items():
        for t,*_,d in h.rows(con,g,p['start'],p['end'],["Combat.damage.taken"]):
            if d['spell']==1235125 and d['original']>450000: hb[g]=t
    for g,t in hb.items():
        s=p['members'][g]; dead=[a for a,x,_ in p['deaths'] if x==g]
        tr=[(round((u-t)/1000,1),round(x),round(y)) for u,x,y in con.execute("select t,x,y from event where guid=? and t between ? and ? and x is not null order by t",(g,t-600,t+8000))]
        if not tr: continue
        x0,y0=tr[0][1:]; far=max((math.hypot(x-x0,y-y0),a) for a,x,y in tr if a<=2.5); back=next((a for a,x,y in tr if a>far[1] and math.hypot(x-x0,y-y0)<=8),None)
        print('pull',p['id'],s,'at',round((t-p['start'])/1000,1),'moved %.0f yd by %.1f s; within 8 yd of its place again at %s s'%(far[0],far[1],back),'dead at',[round(a-(t-p['start'])/1000,1) for a in dead])
