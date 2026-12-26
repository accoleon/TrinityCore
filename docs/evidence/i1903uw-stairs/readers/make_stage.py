"""make_stage.py SET.stage ARCHIVE.sqlite OUT: the fourteen parties of SET.stage (route blood after Sentinel of Winter) with new names, the cooldowns of each those one whole key of the
archive had left at that boss's death: last cast plus the recovery (the spell's, or the shortest gap between two casts of it in any key when that is shorter; talents shorten it).
Prints each key's health and mana-independent state at that second."""
import collections as C,json,re,sqlite3,subprocess,sys
src,arch,out=sys.argv[1:4]; W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'; base={}
db=sqlite3.connect(f'file:{arch}?mode=ro',uri=True)
def rec(s):
    if s not in base:
        def rows(t):
            r=json.loads(subprocess.run([W,'--json','find',t,'--where',f'SpellID={s}'],capture_output=True,text=True).stdout or '[]'); r=r if isinstance(r,list) else r.get('rows',r.get('matches',[])); return [x.get('fields',x) for x in r]
        r=[x for x in rows('SpellCooldowns') if not x.get('DifficultyID')]
        base[s]=max([max(x['RecoveryTime'],x['CategoryRecoveryTime']) for x in r] or [0])/1000
    return base[s]
keys=[]; gaps=C.defaultdict(list)
for k,a,inst,run in db.execute('select id,started_ms,instance_id,run_id from keystone_run').fetchall():
    e=db.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name='Sentinel of Winter' and c.end_by='killed'",(run,inst)).fetchone()[0]
    mem=dict(db.execute('select guid,name from keystone_member where keystone_run=?',(k,))); G=','.join(map(str,mem)); casts=C.defaultdict(list)
    for t,g,p in db.execute(f"select t,guid,payload from event_row where run_id={run} and feature='rotation' and type in('cast_verified','cast_unverified') and guid in ({G}) and t between {a} and {e+500000} order by t"):
        p=json.loads(p)
        if p.get('spell'): casts[mem[g][:-2],p['spell']].append(t)
    for q,at in casts.items(): gaps[q]+=[(y-x)/1000 for x,y in zip(at,at[1:]) if y-x>20000]
    hp={mem[g][:4]:100*h//max(1,m) for g,h,m in db.execute(f'select guid,hp,max_hp from member_sample where run_id={run} and guid in ({G}) and t between {e+30000} and {e+34000} order by t')}
    keys.append((next(iter(mem.values()))[-2:],e,casts,hp))
keys.sort(key=lambda x:x[0])
text=re.sub(r'(?m)^#.*\n','',open(src).read()); parts=re.split(r'(?m)^(?=bot Morvik)',text); parts=[p for p in parts if p.strip()]
assert len(parts)==14==len(keys)
res=['# Fourteen parties of route blood at +21 after Sentinel of Winter, each with the cooldowns of one whole key: readers/make_stage.py.','']
for i,(p,(lab,e,casts,hp)) in enumerate(zip(parts,keys)):
    names=re.findall(r'(?m)^bot (\S+) ',p); p=re.sub(r'(?m)^  cooldown .*\n?','',p).rstrip('\n')
    for n in names: p=re.sub(rf'\b{n}\b',n[:-2]+'w'+'abcdefghijklmn'[i],p)
    new=[n[:-2]+'w'+'abcdefghijklmn'[i] for n in names]; L=[]
    for (who,s),at in sorted(casts.items()):
        if rec(s)<20: continue
        b=[t for t in at if t<=e]
        if not b: continue
        cd=min([g for g in gaps[who,s] if g>=.4*rec(s)]+[rec(s)]); left=round((b[-1]-e)/1000+cd)
        n=next((n for n in new if n.startswith(who)),None)
        if left>=3 and n: L.append(f'  cooldown {n} {s} {left}')
    print(lab,'->w'+'abcdefghijklmn'[i],len(L),'cooldowns; health at the pull',hp)
    res+=[p]+L+['']
open(out,'w').write('\n'.join(res)+'\n')
