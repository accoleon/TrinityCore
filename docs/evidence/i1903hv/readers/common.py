import sqlite3, sys, json, collections as C, math, statistics as st
db, R = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True, timeout=60)
names = dict(c.execute("select guid,name from bot"))
SP = {'Viad':'Brew','Kuko':'Resto','Tufl':'Feral','Tret':'Arms','Saed':'Outlaw'}
ORDER = "va vb vc vd ve vf wa wb wc wd we wf fa fb fc fd fe ff fg fh".split()
ARM = dict({"f"+x:"+24 on" for x in "abcd"},fe="+24 off",ff="+24 off",fg="+24 off",fh="+24 off",va="+20 b11",vb="+20 b11",vc="+20 b11",vd="+20 rule",ve="+20 rule",vf="+20 rule",wa="+24 off",wc="+24 off",we="+24 off",wb="+24 on",wd="+24 on",wf="+24 on")
def parties():
    K = {}
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
        d = json.loads(p)
        if d['result']=='running' and g in names: K.setdefault(names[g][-2:], (t, d['level'], d['instance_id']))
    for s in ORDER:
        if s not in K: continue
        t0,lv,inst = K[s]
        M = {g:SP[n[:4]] for g,n in names.items() if n[-2:]==s and n[:4] in SP}
        q = ",".join(map(str,M))
        ev = [( (t-t0)/1000, g, f+'.'+ty, p, x, y) for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({q}) and t>=? and not (feature in ('heal','metrics','facing','timeline') ) and not (feature='damage' and type in ('done','white','pet_white','stagger_cleared')) order by t,id",(R,t0))]
        wipes=[]
        for t,g,k,p,x,y in ev:
            if k=='wipe.wipe' and '"detected"' in p and (not wipes or t-wipes[-1]>5): wipes.append(t)
        last = c.execute(f"select max(t) from event where run_id=? and guid in ({q}) and feature='damage'",(R,)).fetchone()[0]
        comp = next((t for t,g,k,p,x,y in ev if k=='run.keystone_complete'),None)
        end = min(v for v in (comp, wipes[2]+15 if len(wipes)>2 else None, 2500, (last-t0)/1000) if v is not None)
        enc = [(n,(o-t0)/1000,((z or last)-t0)/1000,r,i) for n,o,z,r,i in c.execute("select name,opened_ms,ended_ms,result,id from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms",(R,inst,t0))]
        yield dict(s=s,t0=t0,lv=lv,inst=inst,M=M,q=q,ev=[e for e in ev if e[0]<=end],end=end,comp=comp,wipes=[w for w in wipes if w<=end],enc=[e for e in enc if e[1]<=end])
def J(p): return json.loads(p)
