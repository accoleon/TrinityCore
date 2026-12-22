"""Shared: the healer deaths with their context (list X) and the hit sizes of the merged base against the +24 reference.
kind(): what a hit is. sim(): the healer's health through its last 10 s with every hit multiplied by f(hit) and the logged heals."""
import pickle,collections,math,json
SETS=['dd','df','dg','dn']
med=lambda L: sorted(L)[len(L)//2] if L else None
NAME={1234681:'Ravenous Bellow',1235125:'Hearty Bellow',1234734:'Spoiled Supplies',1234846:'Toxic Spores',1235129:'Bonespike Slam',1235405:'Bonespiked',1245593:'Putrid Burst',1297701:'Rotten Ground',1297699:'Rotten Supplies',1238439:'Razor Dive',1241214:'Earth Bolt',1238725:'Feast of Misery',0:'Melee'}
# landed swing of the merged base before armor, thousands (i1903ee); armor, Versatility and Earth Shield keep SWING of it
RAW={'Thornclaw Gatherer':1083,'Earthwhisper Tender':1083,'Keen-Eyed Striker':1083,'Curious Yearling':541,'Territorial Matriarch':1805,'Spirit of Hunger':1805,'The Hoardmonger':1815}
SWING=.567*.918*.97
REF=[r for r in pickle.load(open('/tmp/i1903es/ref.pkl','rb')) if r['id']=='26582959'][0]
def refnet():
    d=collections.defaultdict(list)
    for x in REF['hits']:
        if x['tgt']==REF['healer'] and '108271' not in (x['buffs'] or '') and '325174' not in (x['buffs'] or '') and x['amt']+x['abs']>0: d[(x['name'],bool(x['tick']))].append((x['amt']+x['abs'])/1000)
    return d
def load(sets=SETS):
    X=[]
    for s in sets:
        for P in pickle.load(open(f'/tmp/i1903es/d_{s}.pkl','rb')):
            for t,pl,W in P['win']:
                F=[x for x in P['fight'] if x<=t]; st=F[-1]
                for x in reversed(F):
                    if st-x>4000: break
                    st=x
                state={}
                for a,ro,ty,q in P['deaths']:
                    if a<t: state[ro]=(ty,a)
                E=[e for e in P['enc'] if e[4]<=t<=(e[5] or 1<<62)]; pst=min([st]+[e[4] for e in E]); state0=pst
                X.append(dict(pullbefore=[(ro,(t-a)/1000) for a,ro,ty,q in P['deaths'] if ty=='died' and pst<=a<t],pst=pst,n=len(X)+1,s=s,P=P,t=t,pl=pl,W=W,st=st,down={ro:(t-a)/1000 for ro,(ty,a) in state.items() if ty=='died' and ro!='healer'},
                    before=[(ro,(t-a)/1000) for a,ro,ty,q in P['deaths'] if ty=='died' and st<=a<t],
                    back=min([(t-a)/1000 for a,ro,ty,q in P['deaths'] if ro=='healer' and ty=='revived' and a<t] or [1e9]),
                    boss=[e[3] for e in P['enc'] if e[4]<=t<=(e[5] or 1<<62)] or (['The Hoardmonger'] if pl['killer_entry']==241812 else [])))
    return X
def hits(x,span=10): return [(a,q) for a,ro,k,_,_,_,q in x['W'] if ro=='healer' and k=='Combat.damage.taken' and x['t']-span*1000<=a<=x['t']+5 and q['damage']+q['absorbed']>0]
