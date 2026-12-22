"""Per party: sampled positions of every member, the healer's casts, health, deaths, fights. ours(set) -> list of dict. Writes p_<set>.pkl."""
import sqlite3,json,collections,pickle,sys
CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
def load(s):
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True)
    bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
    st={}
    for r,g,t,p in c.execute("select run_id,guid,t,payload from event where subsystem='Group' and feature='run' and type='keystone' and payload like '%\"running\"%'"):
        p=json.loads(p)
        if p['result']=='running': st[(r,g)]=(t,p)
    pre={k: None for k in range(20)}
    byname={n:g for g,(n,k) in bots.items()}
    tankpre=collections.Counter(n[:8] for n,k in bots.values() if k==7).most_common(1)[0][0]
    out=[]
    for (r,g),(t0,p) in st.items():
        suf=bots[g][0][-2:]
        mem={CLS[k]:y for y,(n,k) in bots.items() if n[-2:]==suf and k in CLS}
        out.append(dict(set=s,run=r,suf=suf,t0=t0,mem=mem,inst=p['instance_id']))
    for P in out:
        ids=','.join(map(str,P['mem'].values())); role={g:x for x,g in P['mem'].items()}
        P['pos']={x:[] for x in P['mem']}; P['ev']=[]; P['hp']={x:[] for x in P['mem']}; P['fight']=[]; P['taken']=[]
        nm={bots[g][0]:x for x,g in P['mem'].items()}
        for t,g,sub,f,ty,x,y,z,pl in c.execute(f"select t,guid,subsystem,feature,type,x,y,z,payload from event where run_id={P['run']} and guid in ({ids}) and t>={P['t0']} and map=2825 order by t,id"):
            ro=role[g]
            if x is not None:
                L=P['pos'][ro]
                if not L or L[-1][0]!=t: L.append((t,x,y,z))
            if f=='damage' and ty in('done','taken'):
                q=json.loads(pl)
                if ty=='taken':
                    P['hp'][ro].append((t,q.get('hp'),q.get('max_hp'))); P['taken'].append((t,ro,q.get('spell'),q.get('source_entry'),q.get('health_removed') or 0,q.get('max_hp'),bool(q.get('killed'))))
                    if q.get('source_entry'): P['fight'].append(t)
                elif q.get('target_entry'): P['fight'].append(t)
            elif f=='heal' and ty=='done':
                q=json.loads(pl); x2=nm.get(q['target'])
                if x2: P['hp'][x2].append((t,q.get('target_hp'),q.get('target_max_hp')))
            elif f in('rotation','spacing','owner','follow','avoid','controller','encounter','pull','shelter','lead','run','facing','consumable','heal','metrics','navlink','carry','step') and ty not in('projection','pack_turn','cone','learn_cast'):
                if f in('facing','metrics') and ro!='healer': continue
                P['ev'].append((t,ro,f,ty,pl))
        print(s,P['run'],P['suf'],len(P['ev']),{k:len(v) for k,v in P['pos'].items()},flush=True)
    pickle.dump(out,open(f'p_{s}.pkl','wb'))
load(sys.argv[1])
