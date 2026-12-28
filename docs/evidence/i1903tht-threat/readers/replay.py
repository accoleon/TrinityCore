import sqlite3,collections,bisect,json,statistics as st
def next_of(v):
    m=st.mean(v); return m+st.mean(abs(x-m) for x in v)
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(len(v)*p))]
def load(s):
    d=sqlite3.connect(f'file:zb{s}.sqlite?mode=ro',uri=True)
    spec=dict(d.execute('select distinct guid,spec from keystone_member'))
    ct=collections.defaultdict(list)
    for g,t,p in d.execute("select guid,t,payload from event_row where type in ('cast_verified','cast_unverified')"):
        if g in spec:
            p=json.loads(p); ct[g].append((t-p.get('read_ms',0),p['spell']))
    for v in ct.values(): v.sort()
    tm={g:[x[0] for x in v] for g,v in ct.items()}
    sw=collections.defaultdict(list); cs=collections.defaultdict(lambda:collections.defaultdict(float)); cur={}
    def done(g):
        c=cur.pop(g,None)
        if c: sw[spec[g]].append(c[2])
    for g,t,sp,tg,a in d.execute("select guid,t,spell,target,amount+absorbed from damage_done where kind in (0,1) and source is null and guid in (select guid from keystone_member) order by t,id"):
        i=bisect.bisect_right(tm.get(g,[]),t+150)-1
        own=i>=0 and t-tm[g][i]<=900
        c=cur.get(g)
        if c and t-c[0]>100: done(g);c=None
        if own:
            if sp: cs[g,i][tg]+=a
        elif sp==0 and not c: cur[g]=[t,tg,a]
        elif c and c[1]==tg: c[2]+=a
    casts=collections.defaultdict(list)
    for (g,i),h in cs.items(): casts[spec[g],ct[g][i][1]].append(max(h.values()))
    return d,spec,sw,casts
if __name__=='__main__':
    for s in 'hgf':
        d,spec,sw,casts=load(s)
        light={k:(next_of(v),q(v,.95)) for k,v in sw.items()}
        if s=='h':
            print('clean swing: spec n next p95 max (k)')
            for k,v in sorted(sw.items()): print(' ',k,len(v),round(light[k][0]/1e3,1),round(light[k][1]/1e3,1),round(max(v)/1e3))
        out=collections.defaultdict(lambda:[0,0,0.,0.,0,0.]); rows=0
        for g,p in d.execute("select guid,payload from event_row where type='threat_kept' and feature='target'"):
            p=json.loads(p); sp=spec.get(g)
            if sp is None: continue
            base=1.3 if abs((p['room']+p['mine'])-1.3*(p['tank']+.5*p['tank_per_sec']*p['land_s']))<abs((p['room']+p['mine'])-1.1*(p['tank']+.5*p['tank_per_sec']*p['land_s'])) else 1.1
            room=p['room']+(.25*p['tank_per_sec']*base if p['tank']>0 else 0)
            ln,lm=light.get(sp,(2e3,2e3)); deadly=p['blow_share']/max(1,p['turned'])>=.5
            if p['kind']=='target':
                v=sw.get(sp) or [0]; adds=ln; most=max(ln,lm); amounts=v
            else:
                v=casts.get((sp,p['spell'])); adds=p['adds']
                if v and len(v)>=10 and next_of(v)>0:
                    f=adds/next_of(v); amounts=[x*f for x in v]; most=max(adds,q(amounts,.95))
                else: amounts=[adds]; most=adds
                beside=.19*ln if base==1.1 else 0; adds+=beside; most+=beside
            keep=(most if deadly else adds)>=room and not(not deadly and p['turned']==1 and p.get('struck',0)>=5)
            pt=sum(x>=room for x in amounts)/len(amounts)
            k=('swing' if p['kind']=='target' else 'cast', 'tank 0' if p['tank']<=0 else 'one turns' if p['turned']==1 else 'several')
            o=out[k]; o[0]+=1
            if keep: o[1]+=1;o[2]+=pt
            else: o[4]+=1;o[5]+=pt
        print('zb'+s,'refused: rows, still refused (mean chance the first creature turned), let through (chance)')
        for k,o in sorted(out.items()): print('  ',k,o[0],'| kept',o[1],round(o[2]/max(1,o[1]),2),'| through',o[4],round(o[5]/max(1,o[4]),3))
    for s,inst,sec in (('f',11,1062),('g',9,835)):
        d,spec,sw,casts=load(s)
        k0=d.execute('select started_ms from keystone_run where instance_id=?',(inst,)).fetchone()[0]
        l=sw[71]; print(s,'Arms swing next',round(next_of(l)/1e3),'p95',round(q(l,.95)/1e3))
        for t,p in d.execute("select t,payload from event_row e where instance_id=? and type='threat_kept' and t between ? and ? and guid in (select guid from keystone_member where spec=71)",(inst,k0+sec*1000-4000,k0+sec*1000+1000)):
            p=json.loads(p); v=casts.get((71,p['spell'])) or sw[71]; f=p['adds']/next_of(v) if p['kind']!='target' else 1
            print(round((t-k0)/1e3,2),p['kind'],p['spell'],p['target_guid'][-4:],'adds',round(p['adds']),'p95',round(q(v,.95)*f),'room',round(p['room']),'+tank',round(.25*1.1*p['tank_per_sec']),'tank',round(p['tank']),'turned',p['turned'],'chance',round(sum(x*f>=p['room'] for x in v)/len(v),2))
