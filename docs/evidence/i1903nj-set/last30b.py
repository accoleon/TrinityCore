"""The spells our members lack most in the first gather's last 30 s beside the same player's in the log (mean of our keys, k a second), and the party's rate in the 30 s before."""
import re
src=open('/tmp/nj/last30.py').read(); head,body=src.split("c=sqlite3.connect(",1); exec(head)
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); NM={}
SP={104:'Guardian',257:'Holy Priest',71:'Arms',62:'Arcane',261:'Subtlety',250:'Blood',262:'Elemental',264:'Restoration Shaman',65:'Holy Paladin',72:'Fury',63:'Fire',64:'Frost Mage',103:'Feral',102:'Balance',263:'Enhancement',268:'Brewmaster',260:'Outlaw',70:'Retribution',581:'Vengeance'}
def rate(rows,a,b): return sum(r[4] for r in rows if a<=r[0]<b)/30e3
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); roles={p:q for q in ('tank','healer','dps') for p in x.by_role(q)}; O=x.owner(); own=lambda e:e['sourceID'] if e['sourceID'] in roles else (O.get(e['sourceID']) if isinstance(O,dict) else O(e['sourceID']))
    ab=x.abilities() if callable(getattr(x,'abilities',None)) else getattr(x,'abilities',{}); 
    name=lambda s:str(ab.get(s,'?')) if isinstance(ab,dict) else str(s)
    rows=[q for q in [(x.fs(e['timestamp']),own(e),(e['targetID'],e.get('targetInstance',0)),e.get('abilityGameID'),e.get('amount',0)+e.get('absorbed',0)) for e in x.events('DamageDone','Friendlies',0,200,check=False)] if q[1] in roles]
    end,by,sp,n,g=last(rows); L=collections.Counter(); 
    for (m,s),v in sp.items(): L[name(s)]+=v
    print(f"log {r}: 30 s before {rate(rows,end-60,end-30):5.0f}, last 30 s {rate(rows,end-30,end):5.0f}"); ours=collections.Counter(); ks=c.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=?',(run,'log-'+r)).fetchall()
    for k,inst,s0 in ks:
        M={a:SP.get(b,b) for a,b in c.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        rows=[((t-s0)/1000,m,u,s,a or 0) for t,m,u,s,a in c.execute('select t,guid,target,spell,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(run,inst,s0,s0+200000)) if m in M]
        end,by,sp,n,g=last(rows); print(f"  ours {inst:2d}: 30 s before {rate(rows,end-60,end-30):5.0f}, last 30 s {rate(rows,end-30,end):5.0f} | "+' '.join(f"{M[m]} {v:.0f}" for m,v in sorted(by.items(),key=lambda q:-q[1])))
        for (m,s),v in sp.items(): ours[name(s) if name(s)!='?' else s]+=v/len(ks)
    print('   lacks:',', '.join(f"{k} {L[k]:.0f}/{ours[k]:.0f}" for k,_ in sorted(((k,L[k]-ours[k]) for k in L),key=lambda q:-q[1])[:9]))
