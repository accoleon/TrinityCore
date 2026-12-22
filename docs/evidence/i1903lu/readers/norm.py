"""norm.py: one form for a logged run and one of our parties. T: (t,member,entry,unit,spell,lost,absorbed,before,hp after %,max,killed,kind); roles; B begins; C casts; D deaths; E effigies; cls"""
import pickle,glob,sys,collections as C
LA='/home/accoleon/wowmidnight-runtime/evidence/i1903la/work/'
CL={'DeathKnight':6,'Paladin':2,'Warrior':1,'Rogue':4,'Shaman':7,'Druid':11,'Monk':10,'DemonHunter':12}
def logs():
    for f in sorted(glob.glob(LA+'[BG]*.pkl')):
        n=f.split('/')[-1][:-4]
        D=pickle.load(open(f,'rb')); A=D['actors']; P=D['players']; s0=D['s0']; ent=lambda i:(A.get(i) or {}).get('gameID') or 0; tm=lambda e:(e['timestamp']-s0)/1e3
        sk=lambda e,w='source':(ent(e.get(w+'ID')),(e.get(w+'ID'),e.get(w+'Instance') or 0))
        r=dict(name=n,level=24,T=[],B=[],C=[],D=[],don=C.defaultdict(list),names={p:A[p]['subType'] for p in P},cls={p:CL.get(A[p]['subType'],0) for p in P},aura=[])
        cnt=C.Counter()
        for e in D['DamageTakenF']:
            if e['type']!='damage' or e.get('targetID') not in P: continue
            en,u=sk(e); mx=e.get('maxHitPoints') if e.get('resourceActor')==2 else None
            hp=e.get('hitPoints') if e.get('resourceActor')==2 else None
            if e['abilityGameID']==1 and en>200000: cnt[e['targetID']]+=1
            r['T'].append((tm(e),e['targetID'],en,u,e['abilityGameID'],e.get('amount') or 0,e.get('absorbed') or 0,e.get('unmitigatedAmount') or 0,hp,mx,bool(e.get('overkill')),'periodic' if e.get('tick') else 'spell',e.get('hitType'),e.get('buffs')))
        tank=cnt.most_common(1)[0][0]; r['role']={p:'tank' if p==tank else 'dps' for p in P}
        for e in D['CastsE']:
            en,u=sk(e)
            if e['type'] in('begincast','cast'): r['B' if e['type']=='begincast' else 'C'].append((tm(e),en,u,e['abilityGameID'],e.get('targetID') if e.get('targetID') in P else None))
        for e in D['DamageTakenE']:
            if e['type']=='damage': r['don'][sk(e,'target')].append((tm(e),e.get('sourceID'),e.get('abilityGameID'),e.get('amount') or 0,e.get('overkill') is not None and e.get('overkill')>0,(A.get(e.get('sourceID')) or {}).get('petOwner')))
        for e in D['DeathsF']:
            if e.get('targetID') in P: r['D'].append((tm(e),e['targetID'],e.get('killingAbilityGameID')))
        r['killed']={sk(e,'target'):tm(e) for e in D['DeathsE']}
        for e in D['DebuffsF']: 
            if e.get('targetID') in P: r['aura'].append((tm(e),e['targetID'],e['type'],e['abilityGameID'],sk(e)[0],e.get('stack')))
        yield r
def ours(tag):
    for p in pickle.load(open(f'/home/accoleon/wowmidnight-runtime/evidence/i1903lu/work/{tag}.pkl','rb')):
        r=dict(name=tag+'-'+p['party'],level=p['level'],T=[(t,g,e,u,s or 1,lost,ab,orig,100*hp/max(1,mx),mx,k,kind,None,au) for t,g,e,u,s,lost,ab,orig,hp,mx,k,kind,au,vd,abs_ in p['taken']],B=[],C=[],don=p['don'],names={g:n for g,n in p['names'].items()},cls=p['cls'],killed={},aura=[(t,g,{'apply':'applydebuff'}.get(w,w),s,c,st) for t,g,w,s,c,st in p['aura']],raw=p)
        for t,e,u,s,b,x,y,v,nd in p['bar']: r['B' if b else 'C'].append((t,e,u,s,None))
        D=[]
        for t,g,w,k in p['died']:
            if w!='died': continue
            L=[x for x in p['taken'] if x[1]==g and t-1.5<=x[0]<=t+.1]; kk=[x for x in L if x[10]] or L
            D.append((t,g,(kk[-1][4] or 1) if kk else 0))
        r['D']=D
        cnt=C.Counter(x[1] for x in p['taken'] if x[4]==0 and x[2]>200000)
        cl={10:'tank',6:'tank'}
        r['role']={g:cl.get(k,'dps') for g,k in p['cls'].items()}
        for k,v in p['don'].items():
            for x in v:
                if x[4]: r['killed'][k]=x[0]
        yield r
HEAL={7,2}
