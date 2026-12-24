from common import *
# Rumbling Wards that pulse for 20 s and more: enemies alive with their health at the middle, and the share of the party's damage on the Rumbler in between
RN=int(sys.argv[1]); 
for k in keys(LIVE,RN):
    if not k.snow: continue
    c=[]
    for t,u in k.q("select distinct t,source from damage_taken where run_id=? and instance_id=? and spell=1296519 and t between ? and ? order by t",RN,k.inst,k.snow,k.hi):
        x=[z for z in c if z[2]==u and t-z[1]<3200]
        if x: x[-1][1]=t
        else: c.append([t,t,u])
    for a,b,u in c:
        if b-a<20000: continue
        for lo in range(a,b,20000):
            t=min(lo+10000,b); hp=[]
            for x, in k.q("select distinct unit from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)",RN,k.inst,t,t):
                q=k.q("select hp from creature_sample where run_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1",RN,x,t-2500,t+2500,t); hp.append((k.unit(x)[1][:9]+('*' if x==u else ''),round(q[0][0]/1e6,1) if q else '?'))
            d=Counter(); R=0;ab=0
            for x,am,az in k.q("select target,sum(amount),sum(absorbed) from damage_done where run_id=? and instance_id=? and t between ? and ? group by 1",RN,k.inst,lo,min(b,lo+20000)):
                d[x]+= (am or 0)+(az or 0)
                if x==u: R=(am or 0);ab=(az or 0)
            tr=Counter(k.unit(x)[1][:9] for x, in k.q("select target from damage_done where run_id=? and instance_id=? and t between ? and ? and spell in (6603,0)",RN,k.inst,lo,lo+20000)) 
            print(k.suf,'%.0f-%.0f'%(k.s(a),k.s(b)),'at %.0f'%k.s(t),hp,'Rumbler takes %.1fM + %.1fM absorbed of %.1fM'%(R/1e6,ab/1e6,sum(d.values())/1e6),dict(tr.most_common(3)))
