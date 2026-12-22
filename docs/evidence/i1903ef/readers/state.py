"""One row per member (no tank) and Feast of Misery: the member's state in the 5 s before the first tick, the healer's casts in the
10 s before it, and whether the replay with every defensive and trinket leaves the death (`left`). Writes state.pkl."""
import sqlite3,json,collections,bisect,pickle
from cmp import *
import replay as R
O=[x for x in norm_ours() if x['cls']!='Monk']
# deaths the full replay leaves
left=set()
src=open('replay.py').read().replace("dead+=killed; saved+=killed and ok;","dead+=killed; saved+=killed and ok; LEFT.append((k,x['g'],x['t0'],killed,ok));")
ns={'__name__':'x','LEFT':[]}; exec(src,ns); ns['run'](lambda k:True,1,1,1)
LEFT={(k,g,t):(a,b) for k,g,t,a,b in ns['LEFT']}
AVS={77472:'Healing Wave',1064:'Chain Heal',61295:'Riptide'}
rows=[]; 
for d in ('dd','df','dn'):
    c=sqlite3.connect(f'{d}.sqlite'); bots={g:(n,k) for g,n,k in c.execute("select guid,name,class from bot")}; g2={n:g for g,(n,k) in bots.items()}
    runs=sorted({x['run'] for x in O if x['set']==d}); q=f"run_id in ({','.join(map(str,runs))})"
    parties={(x['run'],x['party']) for x in O if x['set']==d}
    heal=collections.defaultdict(list); mx=collections.defaultdict(list); hcast=collections.defaultdict(list); aur=collections.defaultdict(list); died=collections.defaultdict(list); hdmg=collections.defaultdict(list)
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where {q} and subsystem='Combat' and feature='heal' and type='done' order by t,id"):
        p=json.loads(p); tg=g2.get(p['target'])
        if tg is None or (r,bots[g][0][-2:]) not in parties: continue
        mx[(r,tg)].append((t,p['target_max_hp'],p['target_hp'],p['spell']))
        if bots[g][1]==7: heal[(r,tg)].append((t,p['spell'],p['periodic'],p['effective'],p['crit']))
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where {q} and feature='rotation' and type in('cast_verified','cast_unverified') order by t"):
        if bots[g][1]==7 and (r,bots[g][0][-2:]) in parties: p=json.loads(p); hcast[(r,bots[g][0][-2:])].append((t-p.get('read_ms',0),p['spell'],p.get('target')))
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where {q} and feature='dispel' and type in('applied','ended') order by t"):
        p=json.loads(p)
        if p['aura']==1238801: aur[(r,p['target_guid'] if False else p['target'])].append((t,'applied' if 'why' not in p else p['why']))
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where {q} and feature='damage' and type='taken' and payload like '%\"killed\":true%'"): died[(r,g)].append(t)
    pos=collections.defaultdict(list)
    for r,t,g,x,y in c.execute(f"select run_id,t,guid,x,y from event where {q} and subsystem='Combat' and x is not null order by t"):
        if (r,bots[g][0][-2:]) in parties: pos[(r,g)].append((t,x,y))
    healer={p[-2:]:g for g,(p,k) in bots.items() if k==7}
    for x in O:
        if x['set']!=d: continue
        k=(x['run'],x['g']); t0=x['t0']; H=heal[k]
        i=bisect.bisect_left(H,(t0-12000,)); pre=[h for h in H[i:] if h[0]<t0-20][:400]
        av=[h for h in pre if h[1] in AVS and not h[2]]; anyh=[h for h in pre if not h[2] and h[1] not in AVS]
        M=mx[k]; j=bisect.bisect_left(M,(t0+20,)); m=M[j-1] if j and t0-M[j-1][0]<8000 else None
        dm=[(p['spell'],p['source_entry'],p['health_removed']) for t,p,a,b in x['r']['dmg'] if t0-5000<=t<t0-20]
        hg=healer.get(x['party']); a=pos[k]; b=pos[(x['run'],hg)]
        def at(L): i=bisect.bisect_left(L,(t0,)); return L[max(0,i-1)] if L else None
        pa,pb=at(a),at(b); dist=((pa[1]-pb[1])**2+(pa[2]-pb[2])**2)**.5 if pa and pb else None
        lastd=[t for t in died[(x['run'],hg)] if t<=t0]
        C=[(round((t-t0)/1000,1),s,n) for t,s,n in hcast[(x['run'],x['party'])] if t0-10000<=t<=t0+5000]
        L=LEFT.get(((d,x['run'],x['party']),x['g'],t0),(None,None))
        z={kk:x[kk] for kk in('set','run','party','cls','g','t0','sg','hp0','min','mr','orem','rem','dead','kill','raw','n')}
        z.update(name=bots[x['g']][0],avheal=(round((t0-av[-1][0])/1000,1),AVS[av[-1][1]]) if av else None,otherheal=collections.Counter(h[1] for h in anyh if h[0]>=t0-10000),m0=m and m[1],mhp=m and m[2],pre=dm,dist=dist,rip=any(h[1]==61295 and h[2] and h[0]>=t0-3500 for h in pre),earth=any(h[1]==382024 and h[0]>=t0-3500 for h in pre),casts=C,logged=L[0],saved=L[1],healerdead=lastd and lastd[-1])
        T=[p for t,p,a,b in x['r']['dmg'] if t>=t0-300 and p['spell']==1238725 and p['max_hp']>1e4]
        z['m1']=T[0]['max_hp']/BASE[x['cls']] if T else None; z['h1']=(T[0]['hp']+T[0]['health_removed'])/BASE[x['cls']] if T else None
        rows.append(z)
    print(d,len(rows),flush=True)
pickle.dump(rows,open('state.pkl','wb'))
