"""spentpack.py ARCHIVE: every press, in the 60 s before Nalorakk's first blow, of a spell his first burst window names for that member, that came less than the spell's recovery before
him; with the step's outcome. Recovery: the spell's, or the shortest gap between two of its casts in the archive when that is shorter."""
import sqlite3,sys,json,collections as C,subprocess
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); NAL=246404; WD='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'; base={}
def rows(t,k,s):
    r=json.loads(subprocess.run([WD,'--json','find',t,'--where',f'{k}={s}'],capture_output=True,text=True).stdout or '[]'); r=r if isinstance(r,list) else r.get('rows',r.get('matches',[])); return [x.get('fields',x) for x in r]
def rec(s):
    if s not in base:
        r=[x for x in rows('SpellCooldowns','SpellID',s) if not x.get('DifficultyID')]; v=max([max(x['RecoveryTime'],x['CategoryRecoveryTime']) for x in r] or [0])/1000
        if not v:
            for q in rows('SpellCategories','SpellID',s):
                if q.get('ChargeCategory'): v=max([x['ChargeRecoveryTime'] for x in rows('SpellCategory','ID',q['ChargeCategory'])] or [0])/1000
        base[s]=v
    return base[s]
gaps=C.defaultdict(list); K=[]
for k,run,inst,a,b in c.execute('select id,run_id,instance_id,started_ms,ended_ms from keystone_run order by started_ms').fetchall():
    mem=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,))); sp=dict(c.execute('select guid,spec from keystone_member where keystone_run=?',(k,))); G=','.join(map(str,mem)); b=b or a+2100000
    fb=c.execute(f'select min(t) from damage_done where run_id={run} and guid in ({G}) and target in (select id from unit where entry={NAL}) and t between {a} and {b}').fetchone()[0]
    casts=C.defaultdict(list)
    for t,g,p in c.execute(f"select t,guid,payload from event_row where run_id={run} and feature='rotation' and type in('cast_verified','cast_unverified') and guid in ({G}) and t between {a} and {b} order by t"):
        s=json.loads(p).get('spell')
        if s: casts[g,s].append(t)
    for (g,s),v in casts.items(): gaps[sp[g],s]+=[(y-x)/1000 for x,y in zip(v,v[1:])]
    if fb: K.append((next(iter(mem.values()))[-2:],run,inst,a,b,fb,mem,sp,casts))
n=0
for lab,run,inst,a,b,fb,mem,sp,casts in K:
    w=[json.loads(p) for p, in c.execute("select payload from event_row where run_id=? and type='burst_window' and instance_id=? and t between ? and ? order by t",(run,inst,a,b))]; w=[p['window'] for p in w if p.get('anchor_id')==NAL and p.get('result')=='opened']
    if not w: print(lab,'no window'); continue
    st={}
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and type='order' and instance_id=? and t between ? and ? order by t,id",(run,inst,fb-5000,fb+60000)):
        p=json.loads(p)
        if p.get('kind')=='burst' and p.get('window')==w[0] and p.get('spell'): st[g,int(p['spell'])]=(p['state'],p.get('reason'),p.get('spell_name'))
    out=[]
    for (g,s),v in st.items():
        r=min([x for x in gaps[sp[g],s] if x>=.4*rec(s)]+[rec(s)])
        for t in casts.get((g,s),[]):
            d=(fb-t)/1000
            if 0<d<60 and d<r and rec(s)>=20: out.append((mem[g][:-3],v[2] or s,f'-{d:.0f} s',f'recovery {r:.0f}',v[0],v[1])); n+=1
    print(lab,len(st),'spells named;',out)
print('presses less than the recovery before him:',n)
