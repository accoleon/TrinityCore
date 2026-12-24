from common import *
import random
# usage: compare.py NAME:RUN[,..]  -- staged keys against lq9-lq12 and the logs, both from The Hoardmonger's death (or the staged start) to the Sentinel or 700 s
sp=mc.Spells(); W=700000
AB={1296519:'Rumbling Ward',1239871:'Cryo Surge',1309964:'Harsh Winter',1241464:'Glacial Tomb',1252825:'Harsh Winds',1240280:'Pulverize',1265400:'Frostbite'}
def row(k,rn):
    lo=k.lo; hi=min(k.hi,lo+W); sn=k.snow if k.snow and k.snow<hi else None
    d=[(t,g,s,u) for t,g,s,u in k.q("select t,guid,spell,source from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t",rn,k.inst,lo,hi) if g in k.members]
    # the killing hits of one death (a Death Knight's Purgatory takes several) are one death
    one=[];last={}
    for x in d:
        if x[1] not in last or x[0]-last[x[1]]>12000: one.append(x)
        last[x[1]]=x[0]
    d=one
    cl=[]
    for x in d:
        if cl and x[0]-cl[-1][-1][0]<30000: cl[-1].append(x)
        else: cl.append([x])
    # a wipe is the server's own `recovery` row with why `wipe`
    wip=[]
    for t, in k.q("select t from event_row where run_id=? and instance_id=? and feature='recovery' and type='point' and payload like '%\"why\":\"wipe\"%' and t between ? and ? order by t",rn,k.inst,lo,hi):
        if not wip or t-wip[-1][0][0]>30000: wip.append([(t,)])
    r=dict(suf=k.set[-6:] and k.suf,valley_d=sum(1 for x in d if not sn or x[0]<sn),snow_d=sum(1 for x in d if sn and x[0]>=sn),
        valley_w=sum(1 for c in wip if not sn or c[0][0]<sn),snow_w=sum(1 for c in wip if sn and c[0][0]>=sn),
        snow_min=(hi-sn)/60000 if sn else 0,snow_at=(sn-lo)/1000 if sn else None,sent=(k.sent-sn)/1000 if k.sent and sn and k.sent<=lo+W else None,anysent=(k.sent-lo)/1000 if k.sent else None)
    h=Counter(); 
    if sn:
        for s,n in k.q("select spell,count(*) from damage_taken where run_id=? and instance_id=? and t between ? and ? group by 1",rn,k.inst,sn,hi):
            if s in AB: h[AB[s]]=n
        h['Matriarch swing over 1M']=k.q("select count(*) from damage_taken d join unit u on u.id=d.source where d.run_id=? and d.instance_id=? and d.t between ? and ? and u.entry=241808 and d.spell=0 and d.health_removed+d.absorbed>1000000",rn,k.inst,sn,hi)[0][0]
        h['Yearlings fought']=k.q("select count(distinct c.unit) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241809 and c.begin_ms between ? and ?",rn,k.inst,sn-3000,sn+60000)[0][0]
    r['hits']=h; r['deaths']=[(round((t-lo)/1000),k.members[g][0][:4],AB.get(s) or (sp.name(s) if s else 'melee'),k.unit(u)[1][:14] if u else '?') for t,g,s,u in d]
    return r
def show(tag,rs):
    n=len(rs); m=sum(r['snow_min'] for r in rs)
    print(f"{tag}: {n} keys, wipes valley {sum(r['valley_w'] for r in rs)} snow+ridge {sum(r['snow_w'] for r in rs)}; deaths valley {sum(r['valley_d'] for r in rs)} snow+ridge {sum(r['snow_d'] for r in rs)}; {m:.0f} min snow+ridge ({sum(r['snow_d'] for r in rs)/max(m,.1):.2f} deaths/min); reached the Sentinel in 700 s {sum(r['sent'] is not None for r in rs)}, ever {sorted(round(r['anysent']) for r in rs if r['anysent'])} s after the start")
    H=Counter()
    for r in rs: H.update(r['hits'])
    print('   a party minute:',{a:round(b/max(m,.1),2) for a,b in H.items() if a!='Yearlings fought'},'Yearlings fought in the first minute',[r['hits']['Yearlings fought'] for r in rs if r['snow_min']])
def perm(a,b,N=20000):
    obs=st.mean(a)-st.mean(b); z=a+b; c=0; rnd=random.Random(1)
    for _ in range(N):
        rnd.shuffle(z); c+=(st.mean(z[:len(a)])-st.mean(z[len(a):]))<=obs+1e-9
    return obs,c/N
def ratep(a,b,N=20000):
    # deaths a snow minute; keys shuffled between the two groups with their own minutes
    f=lambda z:sum(x for x,m in z)/max(.1,sum(m for x,m in z)); obs=f(a)-f(b); z=a+b; c=0; rnd=random.Random(1)
    for _ in range(N):
        rnd.shuffle(z); c+=f(z[:len(a)])-f(z[len(a):])<=obs+1e-9
    return f(a),f(b),c/N
if __name__=='__main__':
    base=[]
    for s,rn in SETS:
        rs=[row(k,rn) for k in keys(s,rn) if k.lo]; show(s,rs); base+=[(s,r) for r in rs]
    new=[]
    for a in sys.argv[1:]:
        n,r=a.rsplit(':',1); r=int(r); n=LIVE if n=='live' else n
        for k in keys(n,r):
            if not k.lo: continue
            x=row(k,r); new.append(x); print(x['suf'],{y:z for y,z in x.items() if y not in('hits','suf')})
    show('staged',new)
    for key in('snow_d','snow_w','valley_d'):
        for nm,B in(('lq11+lq12',[r[key] for s,r in base if s in('lq11','lq12') and r['snow_min']]),('lq9-lq12',[r[key] for s,r in base if r['snow_min']])):
            N=[r[key] for r in new if r['snow_min']]
            if N: o,p=perm(N,B); print(f'  {key} a key that reached the snow: staged {st.mean(N):.2f} (n {len(N)}) against {nm} {st.mean(B):.2f} (n {len(B)}), one-sided p {p:.3f}')
    for key in('snow_d','snow_w'):
        for nm,B in(('lq11+lq12',[(r[key],r['snow_min']) for s,r in base if s in('lq11','lq12') and r['snow_min']]),('lq9-lq12',[(r[key],r['snow_min']) for s,r in base if r['snow_min']])):
            A=[(r[key],r['snow_min']) for r in new if r['snow_min']]
            if A: a,b,p=ratep(A,B); print(f'  {key} a minute: staged {a:.3f} against {nm} {b:.3f}, one-sided p {p:.3f}')
