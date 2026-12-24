from common import *
# route pull 25 and later begun by the tank: did members step back for the patrol 12195065 in the first 15 s, how far behind was the party at +18 s, was there a wipe within 90 s
T=defaultdict(lambda:[0,0,0])
for n,rn in SETS+[(LIVE,int(a)) for a in sys.argv[1:]]:
    for k in keys(n,rn):
        if not k.snow: continue
        tk=[g for g,(a,r) in k.members.items() if r=='tank'][0]
        for t, in k.q("select t from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and payload like '%\"result\":\"begin\"%' and t>=? order by t",rn,k.inst,k.snow):
            st_=len({g for g, in k.q("select guid from event_row where run_id=? and instance_id=? and feature='way' and type='round' and payload like '%\"result\":\"back\"%' and payload like '%12195065%' and t between ? and ?",rn,k.inst,t,t+15000) if g!=tk})
            P={g:k.q("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",rn,g,t+18000) for g in k.members}
            P={g:p[0] for g,p in P.items() if p}
            d=st.median(((p[0]-P[tk][0])**2+(p[1]-P[tk][1])**2)**.5/100 for g,p in P.items() if g!=tk)
            w=k.q("select count(*) from event_row where run_id=? and instance_id=? and feature='recovery' and payload like '%\"why\":\"wipe\"%' and t between ? and ?",rn,k.inst,t,t+90000)[0][0]>0
            c=('members step back' if st_>=2 else 'none do')+(', party over 60 yd behind' if d>60 else '')
            T[c][0]+=1; T[c][1]+=w
            if st_>=2 or d>60: print(n[-6:],rn,k.suf,round(k.s(t)),'stepping back',st_,'party behind %.0f'%d,'wipe' if w else '')
for c,x in T.items(): print(c,'pulls',x[0],'wipe within 90 s',x[1])
