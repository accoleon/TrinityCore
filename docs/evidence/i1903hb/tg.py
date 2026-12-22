from g import *
import sys,math,collections as C
for q in gathers(1):
    if (q['run'],q['party']) not in [('p5','ua'),('p5','uc'),('p6','uf')]: continue
    R=q['R'];o=[g for g,v in q['p']['members'].items() if v=='Outlaw'][0]
    t0=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1][0]
    print('==',q['run'],q['party'])
    last=None
    for t,g,k,x,y,d in R:
        if g==o and t0-1<t<t0+21:
            if k in('pull.stand_pack',): continue
            print('%.2f (%.0f,%.0f) %s %s'%(t-t0,x or 0,y or 0,k,str({a:b for a,b in d.items() if a not in('group','instance_id')})[:260]))
