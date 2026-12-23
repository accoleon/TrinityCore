# Both sides in one shape per pull: dict(id,src,len,B=bellow landings,T=throw landings[(t,m,dmg%,hp)],S=spore ticks,A=spore stack changes[(t,m,stack)],D=dispels,H=heals to members,...)
import pickle,collections,json
from plan import P as OP, role, BEL
SP=1234846; TH=1234734
R4={'Elemental':'Elem','Subtlety':'Subt'}
def ref():
    out=[]
    for o in pickle.load(open('ref24.pkl','rb')):
        a=o['a']; nm={k:R4.get(v,v) for k,v in o['spec'].items()}; ev=o['ev']; tm=lambda e:(e['timestamp']-a)/1000
        mx={}
        for e in ev['DamageTaken/F']:
            if e.get('targetID') in nm and e.get('resourceActor')==2: mx.setdefault(nm[e['targetID']],[]).append(e['maxHitPoints'])
        q=dict(id=f"{o['code'][:4]}+{o['lv']}",src='log',len=(o['b']-a)/1000,mx={k:sorted(v)[len(v)//2] for k,v in mx.items()})
        q['taken']=[dict(t=tm(e),m=nm[e['targetID']],s=e['abilityGameID'],dmg=e.get('amount',0),ab=e.get('absorbed',0),orig=e.get('unmitigatedAmount',0),hp=e.get('hitPoints'),mx=e.get('maxHitPoints'),x=e.get('x'),y=e.get('y'),tick=bool(e.get('tick')),over=e.get('overkill',0)) for e in ev['DamageTaken/F'] if e.get('targetID') in nm and e['type']=='damage']
        A=[]; st={}
        for e in ev['Debuffs/F']:
            if e['abilityGameID']!=SP or e.get('targetID') not in nm: continue
            m=nm[e['targetID']]; n={'applydebuff':1,'removedebuff':0}.get(e['type'],e.get('stack'))
            if e['type']=='refreshdebuff': n=st.get(m,1)
            st[m]=n; A.append((tm(e),m,n,e['type']))
        q['A']=A
        q['D']=[(tm(e),nm.get(e['sourceID'],o['actors'].get(e['sourceID'],{}).get('name')),e['abilityGameID'],nm[e['targetID']]) for e in ev['Dispels/F'] if e['extraAbilityGameID']==SP and e['targetID'] in nm]
        q['heal']=[dict(t=tm(e),by=nm.get(e['sourceID'],o['actors'].get(e['sourceID'],{}).get('name')),m=nm.get(e['targetID']),s=e['abilityGameID'],amt=e.get('amount',0),over=e.get('overheal',0),kind=e['type'],hp=e.get('hitPoints'),mx=e.get('maxHitPoints'),tick=bool(e.get('tick'))) for e in ev['Healing/F'] if e.get('targetID') in nm]
        q['cast']=[dict(t=tm(e),m=nm[e['sourceID']],s=e['abilityGameID'],tg=nm.get(e.get('targetID')),x=e.get('x'),y=e.get('y'),res=e.get('classResources'),hp=e.get('hitPoints'),mx=e.get('maxHitPoints')) for e in ev['Casts/F'] if e['type']=='cast' and e.get('sourceID') in nm]
        q['ecast']=[(tm(e),e['type'],e['abilityGameID']) for e in ev['Casts/E']]
        q['death']=[(tm(e),nm.get(e['targetID'])) for e in ev['Deaths/F']]
        out.append(q)
    return out
def ours():
    out=[]
    for p in OP:
        q=dict(id=p['id'],src='ours',len=(p['enc']['ended_ms']-p['enc']['opened_ms'])/1000,mx={})
        mx={}; T=[];A=[];D=[];H=[];C=[];st={}
        for t,n,fe,ty,d in p['ev']:
            if (fe,ty)==('damage','taken'):
                m=role(n); mx.setdefault(m,[]).append(d['max_hp'])
                T.append(dict(t=t,m=m,s=d['spell'],dmg=d['health_removed'],ab=d['absorbed'],orig=d['original'],hp=d['hp'],mx=d['max_hp'],x=None,y=None,tick=d['kind']=='periodic',over=d['overkill']))
                if d['spell']==SP and d['kind']=='periodic': pass
            elif (fe,ty)==('dispel','applied') and d['aura']==SP: A.append((t,role(d['target']),1,'applydebuff'))
            elif (fe,ty)==('dispel','ended') and d['aura']==SP: A.append((t,role(d['target']),0,d['why']))
            elif (fe,ty)==('dispel','cast') and d['aura']==SP: D.append((t,role(d['dispeller']),d['spell'],role(d['target']),d['result'],d.get('triggered')))
            elif (fe,ty)==('heal','done') and role(d['target']) in('Holy','Elem','Arms','Subt','Blood'):
                H.append(dict(t=t,by=role(n),m=role(d['target']),s=d['spell'],amt=d['effective'],over=d['overheal'],kind='heal',hp=d['target_hp'],mx=d['target_max_hp'],tick=d['periodic'],ab=d['absorbed']))
            elif (fe,ty)==('rotation','cast_verified'): C.append(dict(t=t,m=role(n),s=d['spell'],tg=role(d.get('target')),mana=d.get('power_before')))
        q.update(mx={k:sorted(v)[len(v)//2] for k,v in mx.items()},taken=T,A=A,D=D,heal=H,cast=C,death=[(t,role(n)) for t,n,fe,ty,d in p['ev'] if (fe,ty)==('damage','taken') and d['killed']],raw=p)
        out.append(q)
    return out
def bell(q):
    B=[]
    for e in q['taken']:
        if e['s'] in BEL and not e['tick'] and e['t']>0 and (not B or e['t']-B[-1]>15): B.append(e['t'])
    return B
if __name__=='__main__':
    X=ref()+ours(); pickle.dump(X,open('norm.pkl','wb'))
    for q in X: print(q['id'],round(q['len']),[round(b) for b in bell(q)],{k:round(v/1e6,2) for k,v in q['mx'].items()},'ticks',sum(e['s']==SP for e in q['taken']),'thr',sum(e['s']==TH for e in q['taken']),'deaths',[(round(t),m) for t,m in q['death']])
