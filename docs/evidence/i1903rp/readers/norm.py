"""Gathers of 8 or more creatures of both sides in one shape -> gathers.pkl. Times in seconds; the stand of both sides is the first second from which
the tank stays within 12 yd for 6 s after 70 % of the pack fights."""
import sqlite3,json,sys,math,pickle,glob,bisect
from collections import defaultdict
import refs_lib as R
mc=R.mc
STAY,STAYYD,SHARE=6.0,12.0,0.7
def at(tr,t):
    ts=[p[0] for p in tr]; i=bisect.bisect_left(ts,t)
    if i==0: return tr[0][1:] if tr[0][0]-t<1.5 else None
    if i==len(tr): return tr[-1][1:] if t-tr[-1][0]<1.5 else None
    a,b=tr[i-1],tr[i]
    if b[0]-a[0]>4: return None
    f=(t-a[0])/max(1e-6,b[0]-a[0]); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
def stand(tr,contact,first,hi):
    o=sorted(first); k=o[max(0,math.ceil(SHARE*len(o))-1)]
    t=max(contact,k)
    while t<hi:
        p=at(tr,t)
        if p and all((q:=at(tr,t+d)) and math.dist(p,q)<=STAYYD for d in [x*0.5 for x in range(1,int(2*STAY)+1)]): return t
        t+=0.25
    return None
def clusters(first):
    out=[];cur=[]
    for t,k in sorted((t,k) for k,t in first.items()):
        if cur and t-cur[-1][0]>7: out.append(cur);cur=[]
        cur.append((t,k))
    if cur: out.append(cur)
    return out
def gathers(first,tr,dead,gmin=8):
    """clusters of first contacts of gmin or more -> (contact, stand, keys); a contact while more than two creatures of an earlier fight live is no new gather."""
    out=[]
    for c in clusters(first):
        if len(c)<gmin: continue
        ct=c[0][0]; st=stand(tr,ct,[t for t,k in c],c[-1][0]+25)
        alive=sum(1 for k,t in first.items() if t<ct-0.1 and dead.get(k,1e9)>ct and ct-t<120)
        out.append((ct,st,[k for t,k in c],alive))
    return out
def ours():
    D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'+(sys.argv[1] if len(sys.argv)>1 else 'rg.sqlite')
    c=sqlite3.connect(f'file:{D}?mode=ro',uri=True); G=[]
    name={r[0]:r[1] for r in c.execute('select guid,name from bot')}
    for suf in ('aa','ab','ac','ad','ba','bb','bc','bd'):
        pg=[g for g,n in name.items() if n[-2:]==suf and n[:-2] in('Kedrel','Braev','Gelvein','Gouglor','Tethou')]; tk=[g for g in pg if name[g].startswith('Kedrel')][0]
        first={};dead={}
        for g in pg:
            for t,ty,p in c.execute("select t,type,payload from event where run_id=2 and guid=? and map=2825 and feature='damage' and type in('done','taken')",(g,)):
                d=json.loads(p); k=d.get('target_guid') if ty=='done' else d.get('source_guid')
                e=d.get('target_entry') if ty=='done' else d.get('source_entry')
                if not k or not k.startswith('Creature') or e in(246404,241812,241813.5): continue
                if ty=='taken' and k not in first and not d.get('damage') and not d.get('absorbed') and d.get('kind')!='melee': continue
                first[k]=min(first.get(k,1e18),t/1000)
                if ty=='done' and d.get('killed'): dead[k]=t/1000
        ent={k:int(k.split('-')[5]) for k in first}
        tr=[];casts=[];hp=[];sp=[];taken=[];wa=[];rows=[];auras=[];died=[]
        for t,f,ty,x,y,p in c.execute("select t,feature,type,x,y,payload from event where run_id=2 and guid=? and map=2825 order by t,id",(tk,)):
            t/=1000
            if x is not None and (not tr or t-tr[-1][0]>=0.2): tr.append((t,x,y))
            if (f,ty) in(('rotation','cast_verified'),('rotation','cast_unverified')):
                d=json.loads(p)
                if ty=='cast_verified' or d.get('why') not in mc.NOT_CAST: casts.append((t,d['spell'],d))
            elif (f,ty)==('rotation','interrupt') and json.loads(p).get('what')=='kick': casts.append((t,47528,{}))
            elif (f,ty)==('cooldown','cast'):
                d=json.loads(p)
                if not any(abs(t-a)<0.5 and s==d['spell'] for a,s,_ in casts[-8:]): casts.append((t,d['spell'],d))
            elif (f,ty)==('encounter','move_ability'):
                d=json.loads(p)
                if d.get('result')=='ok': casts.append((t,d['spell'],d))
            elif (f,ty)==('pull','chain'):
                d=json.loads(p); rows.append((t,d))
                if d.get('result')=='draw' and not d.get('cast_result'): casts.append((t,d['spell'],dict(d,draw=1)))
            elif (f,ty)==('pull','secure'): d=json.loads(p); d['result']='secure_'+d['result']; rows.append((t,d))
            elif (f,ty)==('pull','stand_pack'): sp.append((t,json.loads(p)))
            elif (f,ty)==('damage','taken'):
                d=json.loads(p); taken.append((t,d.get('damage',0),d.get('absorbed',0),d.get('source_entry'),d.get('spell')))
                if d.get('max_hp'): hp.append((t,100*d['hp']/d['max_hp']))
            elif (f,ty)==('metrics','aura'): d=json.loads(p); auras.append((t,d['what'],d['spell'],d.get('stacks'),d.get('max_duration_ms'),d.get('remaining_ms')))
            elif (f,ty)==('death','died'): died.append(t)
        for t,d in sp: hp.append((t,d['tank_hp_pct']))
        hp.sort()
        for ct,st,ks,alive in gathers(first,tr,dead):
            w=lambda L:[r for r in L if ct-20<=r[0]<=(st or ct+40)+25]
            G.append(dict(side='ours',id=suf,lv=20 if suf[0]=='a' else 24,contact=ct,stand=st,n=len(ks),alive=alive,first={k:first[k] for k in ks},ent=ent,track=w(tr),casts=w(casts),hp=w(hp),
                sp=w(sp),taken=w(taken),rows=w(rows),auras=w(auras),died=[t for t in died if ct<=t<=(st or ct+40)+25]))
    return G
def logs():
    G=[]
    for f in glob.glob('log-*.pkl'):
        r=pickle.load(open(f,'rb')); a=r['a']; A=r['actors']; ev=r['ev']; tk=[k for k,v in r['spec'].items() if v=='Blood'][0]
        T=lambda e:(e['timestamp']-a)/1000
        own=set(r['spec'])|{i for i,x in A.items() if x.get('petOwner') in r['spec']}
        npc=lambda i:A.get(i,{}).get('type')=='NPC' and i not in own
        ID=lambda i:A[i].get('gameID')
        first={};dead={};ent={}; pos=defaultdict(list); tr={}; hp=[];taken=[]
        for dt in('DamageDone','DamageTaken'):
            for e in ev[dt]:
                s,g=e.get('sourceID'),e.get('targetID'); t=T(e)
                if e['type']!='damage': continue
                k=(g,e.get('targetInstance',0)) if npc(g) else (s,e.get('sourceInstance',0)) if npc(s) else None
                if k and ID(k[0]) not in(246404,241812,244759): first[k]=min(first.get(k,1e9),t); ent[k]=ID(k[0])
        for dt in('DamageDone','DamageTaken','Casts','Healing'):
            for e in ev[dt]:
                if 'x' not in e: continue
                who=(e.get('sourceID'),e.get('sourceInstance',0)) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance',0)); t=T(e)
                if who[0]==tk:
                    tr[t]=(t,e['x']/100,e['y']/100)
                    if e.get('maxHitPoints'): hp.append((t,100*e['hitPoints']/e['maxHitPoints']))
                elif npc(who[0]): pos[who].append((t,e['x']/100,e['y']/100,100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1))))
        for e in ev['Deaths']: dead[(e['targetID'],e.get('targetInstance',0))]=T(e)
        tr=sorted(tr.values()); hp.sort()
        casts=[(T(e),e['abilityGameID'],e) for e in ev['Casts'] if e['type']=='cast' and e['sourceID']==tk and e['abilityGameID'] not in mc.NOT_A_CAST]
        dd=[];
        for t,s,e in casts:
            if any(abs(t-x[0])<0.35 and x[1]==s for x in dd[-6:]): continue
            dd.append((t,s,e))
        taken=[(T(e),e.get('amount',0),e.get('absorbed',0) or 0,ID(e['sourceID']) if npc(e.get('sourceID')) else 0,e['abilityGameID'],e.get('targetID')) for e in ev['DamageTaken'] if e.get('targetID')==tk]
        # on whom each creature strikes: its melee and casts at members
        hits=[(T(e),(e.get('sourceID'),e.get('sourceInstance',0)),e.get('targetID')==tk,e['abilityGameID']) for e in ev['DamageTaken'] if npc(e.get('sourceID')) and e['type']=='damage']
        auras=[(T(e),e['type'],e['abilityGameID'],e.get('stack')) for e in ev['Buffs'] if e.get('targetID')==tk]
        tkdmg=[(T(e),(e['targetID'],e.get('targetInstance',0)),e['abilityGameID']) for e in ev['DamageDone'] if e['type']=='damage' and (e['sourceID']==tk or A.get(e['sourceID'],{}).get('petOwner')==tk) and npc(e['targetID'])]
        died=[]
        for ct,st,ks,alive in gathers(first,tr,dead):
            w=lambda L:[q for q in L if ct-20<=q[0]<=(st or ct+40)+25]
            G.append(dict(side='logs',id=r['code'],lv=r['lv'],contact=ct,stand=st,n=len(ks),alive=alive,first={k:first[k] for k in ks},ent=ent,track=w(tr),casts=w(dd),hp=w(hp),taken=w(taken),auras=w(auras),
                hits=w(hits),tkdmg=w(tkdmg),pos={k:w(v) for k,v in pos.items() if w(v)},dead=dead))
    return G
if __name__=='__main__':
    out=sys.argv[2] if len(sys.argv)>2 else 'gathers.pkl'
    G=ours()+(logs() if len(sys.argv)<3 else []); pickle.dump(G,open(out,'wb'))
    for s in('ours','logs'):
        L=[g for g in G if g['side']==s]; print(s,len(L),'with a stand',sum(1 for g in L if g['stand']),'draw s',sorted(round(g['stand']-g['contact']) for g in L if g['stand']))
