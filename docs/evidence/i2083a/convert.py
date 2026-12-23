"""Loads a version 8 archive into the version 9 schema: the typed rows a server of version 9 writes for the same events."""
import json,sqlite3,sys,os,time
old,new,schema=sys.argv[1:4]
if os.path.exists(new): os.remove(new)
o=sqlite3.connect(f'file:{old}?mode=ro',uri=True); n=sqlite3.connect(new)
n.executescript('PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF;'+open(schema).read()+'PRAGMA user_version=9;')
for (t,) in o.execute("select name from sqlite_master where type='table' and name not in ('event') and name not like 'sqlite_%'").fetchall():
    cols=[c[1] for c in o.execute(f'pragma table_info({t})')]
    n.execute(f'delete from {t}')
    n.executemany(f"insert into {t} ({','.join(cols)}) values ({','.join('?'*len(cols))})",o.execute(f"select {','.join(cols)} from {t}"))
units={}
def unit(guid,entry,name,low=0):
    if name=='' and not guid: return None
    k=(guid or name,entry or 0)
    if k not in units:
        units[k]=len(units)+1
        n.execute('insert into unit values(?,?,?,?,?)',(units[k],guid or '',low,entry or 0,name or ''))
    return units[k]
sc=lambda v,s:None if v is None else round(v*s)
tx=lambda v:v or None
def pre(r): return (r[0],r[1],r[2],r[3],None,r[8],sc(r[9],100),sc(r[10],100),sc(r[11],100),r[12])
def ins(t,vals): 
    n.execute(f"insert into {t} values ({','.join('?'*len(vals))})",vals)
KIND={'melee':0,'spell':1,'periodic':2,'other':3}
PROJ='now_pct projected_pct loss_pct random_hit_pct rate_loss_pct due_pct melee_pct swings arriving_pct arriving periodic_pct stagger_pct own_shield_pct own_heal_spell own_heal_pct cast_pct health_share health_share_other stagger_left hits_scale sure_pct heal_rate_pct_per_sec look_ahead_ms party_incoming_6s_pct pack_arrivals_3s'.split()
RAW={'arriving','own_heal_spell','look_ahead_ms','pack_arrivals_3s'}
t0=time.time()
for r in o.execute('select id,run_id,t,guid,subsystem,feature,type,by,map,x,y,z,level,payload,attempt_id,trip_id from event order by id'):
    k=(r[4],r[5],r[6]); g=json.loads(r[13]) if k[0]=='Combat' and k[1] in('damage','heal') else None
    if k==('Combat','damage','done'):
        s=unit('',g['source_entry'],g['source']) if 'source' in g else None
        ins('damage_done',pre(r)+(g['spell'],unit(g['target_guid'],g['target_entry'],g['target']),g['amount'],0,KIND[g['kind']],
            g['killed']|g['crit']<<1|bool(g.get('reflected'))<<2,s))
    elif k==('Combat','heal','done'):
        s=unit('',g['source_entry'],g['source']) if 'source' in g else None
        ins('heal_done',pre(r)+(g['spell'],unit(g['target_guid'],g['target_entry'],g['target']),g['amount'],g['effective'],g['absorbed'],
            g['crit']|g['periodic']<<1,g['target_hp'],g['target_max_hp'],s))
    elif k==('Combat','damage','taken'):
        m='clean' in g
        ins('damage_taken',pre(r)+(unit(g['source_guid'],g['source_entry'],g['source']),g['spell'],g['school'],tx(g['kind']),tx(g['outcome']),g['original'],
            g['damage'],sc(g['damage_mult'],1e6),sc(g['health_mult'],1e6),g['health_removed'],g['overkill'],g['absorbed'],tx(g['absorbs']),g['blocked'],
            g['resisted'],g['staggered'],g['own_absorbed'],g['hp'],g['max_hp'],int(g['killed']))+((g['clean'],g['armor'],sc(g['vers_dr'],1e3),
            tx(g['taken_auras']),sc(g['block_pct'],1e3),sc(g['crit_block_pct'],1e3),sc(g['parry_pct'],1e3),sc(g['dodge_pct'],1e3),int(g['front']),
            int(g['cast_no_defense'])) if m else (None,)*10))
    elif k==('Combat','damage','white'):
        ins('damage_white',pre(r)+(g['spell'],tx(g['hand']),tx(g['outcome']),g['original'],g['absorbed'],unit('',g['target_entry'],'e%d'%g['target_entry']),
            sc(g['ap'],1e3),sc(g['phys_pct'],1e6),sc(g['auto_pct'],1e6),sc(g['total_pct'],1e6),sc(g['vers_pct'],1e3),sc(g['crit_pct'],1e3),
            g['crit_rating'],sc(g['primary'],1e3),tx(g['auras'])))
    elif k==('Combat','damage','pet_white'):
        ins('damage_pet_white',pre(r)+(unit('',g['caster_entry'],g['caster']),unit('',g['target_entry'],'e%d'%g['target_entry']),tx(g['outcome']),
            g['original'],g['absorbed']))
    elif k==('Combat','heal','projection'):
        ins('heal_projection',pre(r)+(unit('Player-%d'%g['member_guid'],0,g['member'],g['member_guid']),)+tuple(g[c] if c in RAW else sc(g[c],1e3) for c in PROJ)
            +(tx(g['periodic']),r[14],r[15]))
    else: ins('event_row',r+(None,))
n.commit(); print('converted',round(time.time()-t0,1),'s',os.path.getsize(old),'->',os.path.getsize(new))
