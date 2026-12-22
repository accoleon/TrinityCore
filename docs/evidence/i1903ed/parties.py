"""Per party of an archive run: its fights from combat damage (a gap of 6 s ends one), the creatures struck, kills, lust and potion casts."""
import sqlite3,json,collections,sys,pickle,os
RUNS={'df':[2,3],'dg':[2,3,5,6]}
def build(d):
    p=f'/tmp/ed/{d}.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    c=sqlite3.connect(f'file:/tmp/ed/{d}.sqlite?mode=ro&immutable=1',uri=True)
    names=dict(c.execute("select guid,name from bot")); out={}
    ks={}; mem=collections.defaultdict(dict)
    for r,t,g,p_ in c.execute("select run_id,t,guid,payload from event where subsystem='Group' and feature='run' and type='keystone' order by t"):
        j=json.loads(p_)
        if j['result']=='running': ks[(r,j['group'])]=t
        if j['result']=='member_at_insert': mem[(r,j['group'])][j['member']]=1
    keys=sorted(ks); base={}
    for k in keys:
        out[k]=dict(key=ks[k],dmg=[],kills=[],lust=[],pots=[],cap=[],chain=[],qual=[],eng=[],deaths=[],members=sorted(mem[k]),aura=[],cds=[],aheads=[])
        for m in mem[k]: base[(k[0],m)]=k
    # a bot plays one keystone per run id except where parties are recreated: the latest keystone start before t
    byname=collections.defaultdict(list)
    for k in keys:
        for m in out[k]['members']: byname[(k[0],m)].append((ks[k],k))
    def party(r,n,t):
        l=[x for x in byname.get((r,n),[]) if x[0]-120000<=t]
        return max(l)[1] if l else None
    q="select run_id,t,guid,feature,type,payload from event where run_id in (%s) and (subsystem='Combat' and ((feature='damage' and type='done') or (feature='cooldown' and type='cast') or (feature='rotation' and type='lust_order') or type='keystone_lust' or (feature='metrics' and type='aura' and payload like '%%\"spell\":2825%%') or (feature='death' and type='died')) or type='used' or (subsystem='Group' and feature='pull' and type in ('capacity','chain','kill','engaged','route_pull'))) order by t"%','.join(map(str,RUNS[d]))
    for r,t,g,f,ty,pl in c.execute(q):
        j=json.loads(pl); k=(r,j['group']) if 'group' in j else party(r,names.get(g),t)
        if k not in out: continue
        o=out[k]; s=(t-o['key'])/1000; n=names.get(g)
        if ty=='done': 
            if j.get('target_entry'): o['dmg'].append((s,j['target_guid'],j['target_entry'],j['amount'],j.get('killed')))
        elif ty=='kill': o['kills'].append((s,j['guid'],j['entry'],j.get('spawn_id')))
        elif ty=='engaged': o['eng'].append((s,j['guid'],j['entry'],j.get('spawn_id')))
        elif ty=='lust_order': o['lust'].append((s,j))
        elif ty=='keystone_lust': o['qual'].append((s,j))
        elif ty=='aura': o['aura'].append((s,n,j.get('what')))
        elif ty=='used': 
            if j.get('category')=='damage_potion': o['pots'].append((s,n))
        elif ty=='died': o['deaths'].append((s,n))
        elif ty=='cast': o['cds'].append((s,n,j.get('spell')))
        elif ty=='capacity':
            (o['aheads'] if j['result']=='ahead' else o['cap']).append((s,j))
        elif ty=='chain': o['chain'].append((s,j))
        elif ty=='route_pull': o['chain'].append((s,dict(j,result='route_pull')))
    pickle.dump(out,open(p,'wb')); return out
if __name__=='__main__':
    for d in ('df','dg'):
        o=build(d); print(d,len(o)); 
        for k,v in o.items(): print(k,v['members'][0] if v['members'] else None,len(v['dmg']),round(v['dmg'][-1][0]) if v['dmg'] else 0,'lust',[round(x[0]) for x in v['lust'] if not x[1].get('what')],'deaths',len(v['deaths']))
