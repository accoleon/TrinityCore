"""Death Grip and Dark Command from the first contact to the stand: what the creature did"""
import pickle,math,sys
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
nm={49576:'Grip',56222:'Command',195292:'Caress',50842:'Boil',43265:'DnD'}
V='-v' in sys.argv; T={}
def near(L,t,tol):
    b=min(L,key=lambda r:abs(r[0]-t),default=None); return b if b and abs(b[0]-t)<=tol else None
for side in('logs','ours'):
    K=Counter(); n=0; sec=0
    for g in G:
        if g['side']!=side: continue
        n+=1; sec+=g['stand']-g['contact']
        for c in g['casts']:
            t,s,d=c
            if s not in(49576,56222) or not g['contact']-1<=t<g['stand']: continue
            if side=='logs':
                k=(d.get('targetID'),d.get('targetInstance',0)); f=g['first'].get(k); f=f if f is not None else 1e9
                h=[x for x in g['hits'] if x[1]==k and t-2.5<=x[0]<=t+0.3]
                on='member' if any(not x[2] for x in h) else 'tank' if h else '?'
                p=at(g['track'],t); q=near(g['pos'].get(k,[]),t,1.0); yd=math.dist(p,q[1:3]) if p and q else None
                state='tag (first contact)' if t<=f+.35 else 'on a member' if on=='member' else 'on tank' if on=='tank' else 'fights, victim unknown'
            else:
                if d.get('draw'): state='tag (run draw)'; yd=d.get('distance')
                else:
                    yd=d.get('cast_distance'); sp=near(g['sp'],t-0.2,0.8)
                    if not sp: state='no row'
                    else:
                        # far list: entry:yd:cast:victim
                        far=[x.split(':') for x in sp[1]['far'].split(';') if x]; e=str(d.get('target_entry'))
                        loose=[x for x in far if x[3] not in('tank','none')]; m=[x for x in loose if x[0]==e]
                        o=sp[1]['fighting']-sp[1]['on_tank']
                        state='on a member' if m or o else 'on tank'
                    if not d.get('aura') and False: pass
            K[nm[s],state]+=1
            if V: print(side,g['id'][:4],g['lv'],f"{t-g['contact']:.1f}s, stand in {g['stand']-t:.1f}",nm[s],state,'yd',yd and round(yd,1))
    print(side,n,'gathers',round(sec),'s'); 
    for k,v in sorted(K.items()): print('   ',*k,v,f'{10*v/sec:.2f} per 10 s')
