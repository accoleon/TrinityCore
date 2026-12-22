"""Our deaths in a keystone trash fight by call, charge and outcome. usage (beside deaths.sqlite): calls.py"""
import sqlite3,json,collections,statistics as st
db=sqlite3.connect('deaths.sqlite')
P=collections.defaultdict(list)
for s,r,t,n,f,ty,p in db.execute("select src,run,t,name,feature,type,payload from event where feature in ('recovery','death','pull') order by t"):
    if n: P[s,r,n[-2:]].append((t/1000,n,f,ty,json.loads(p)))
rows=[]
for k,ev in P.items():
    wipes=[t for t,n,f,ty,d in ev if ty=='point' and d.get('why')=='wipe']
    calls=[(t,n,d) for t,n,f,ty,d in ev if f=='recovery' and ty=='call']
    cl=[t for t,n,f,ty,d in ev if f=='pull' and ty=='pull' and d.get('result')=='cleared']
    for t,n,f,ty,d in ev:
        if ty!='died' or f!='death': continue
        c=[x for x in calls if x[1]==n and -0.5<x[0]-t<2]
        if not c or c[0][2]['wipe'] or c[0][2]['encounter'] or not c[0][2]['party_in_combat']: continue
        if any(t-1<w<t+30 for w in wipes): grp='wipe within 30 s'
        elif any(t-1<w<t+150 for w in wipes): grp='wipe later'
        else: grp='no wipe'
        up=[x for x in ev if x[3]=='revived' and x[1]==n and x[0]>t][:1]
        left=[x-t for x in cl if x>t][:1]
        rows.append((grp,c[0][2]['call'],c[0][2]['charges'],up and round(up[0][0]-t,1),up and up[0][4]['how'],left and round(left[0],1)))
T=collections.defaultdict(list)
for g,c,ch,up,how,left in rows: T[g,c,'charge' if ch else 'none',how or 'never'].append((up or 0,left or 0))
for k,v in sorted(T.items(),key=lambda x:str(x[0])): print(k,'n',len(v),'stood up med',round(st.median(a for a,b in v),1),'fight left med',round(st.median(b for a,b in v),1))
