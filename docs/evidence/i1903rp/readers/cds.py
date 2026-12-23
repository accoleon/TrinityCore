"""Vampiric Blood, Dancing Rune Weapon and Death and Decay round the stand"""
import pickle,math,glob
from collections import Counter,defaultdict
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
boss={}; allc={}
for f in glob.glob('log-*.pkl'):
    r=pickle.load(open(f,'rb')); boss[r['code']]=[p['fight_start_s'] for p in r['rec']['pulls'] if p.get('wow_encounter_id') or p.get('boss')]
    tk=[k for k,v in r['spec'].items() if v=='Blood'][0]
    for s in(55233,49028,43265):
        T=sorted((e['timestamp']-r['a'])/1000 for e in r['ev']['Casts'] if e['sourceID']==tk and e['type']=='cast' and e['abilityGameID']==s); allc[r['code'],s]=[t for i,t in enumerate(T) if i==0 or t-T[i-1]>.4]
q=lambda x,p=.5:round(sorted(x)[min(len(x)-1,int(len(x)*p))],1) if x else None
def hp(g,t):
    L=[h for h in g['hp'] if h[0]<=t+.1]; return L[-1][1] if L and t-L[-1][0]<4 else None
def fighting(g,t):
    if g['side']=='logs': return sum(1 for k,f in g['first'].items() if f<=t+.3 and g['dead'].get(k,1e9)>t)
    s=[d for tt,d in g['sp'] if abs(tt-t)<1]; return s[0]['fighting'] if s else None
for s,nm in((55233,'Vampiric Blood'),(49028,'Dancing Rune Weapon'),(43265,'Death and Decay')):
    for side in('logs','ours'):
        L=[g for g in G if g['side']==side]; n=len(L); B=Counter(); H=defaultdict(list);F=defaultdict(list); anyc=0
        rows=[]
        for g in L:
            hit=False; seen=set()
            for t,x,_ in g['casts']:
                if x!=s: continue
                d=t-g['stand']; 
                if t<g['contact']-1 or d>=15: continue
                b='draw, over 5 s before' if d<-5 else '5-3 s before' if d<-3 else '3-0 s before' if d<0 else '0-1.5 s after' if d<1.5 else '1.5-5 s after' if d<5 else '5-15 s after'
                if b not in seen: B[b]+=1; seen.add(b)
                hit=True
                if hp(g,t-.1): H[b].append(hp(g,t-.1))
                if fighting(g,t) is not None: F[b].append(fighting(g,t))
            anyc+=hit
            # ready at contact?
        print(nm,side,n,f'gathers with a cast {100*anyc//n}%:',{b:(f'{100*B[b]//n}%','health',q(H[b]),'creatures',q(F[b],.25),q(F[b])) for b in('draw, over 5 s before','5-3 s before','3-0 s before','0-1.5 s after','1.5-5 s after','5-15 s after')})
    if s!=43265:
        # logs: availability: gathers in which it was ready at the stand-3 (cooldown 90 for DRW; VB recharged by casts: ready if a cast followed within 3 s?), and whether kept
        L=[g for g in G if g['side']=='logs']; k=Counter(); rows=[]
        for g in L:
            C=allc[g['id'],s]; prev=[t for t in C if t<g['contact']-1]; nxt=[t for t in C if t>=g['contact']-1]
            cd=90 if s==49028 else 60
            ready=not prev or g['stand']-prev[-1]>=cd-1
            nb=min([b-g['stand'] for b in boss[g['id']] if b>g['stand']] or [999])
            used=[t-g['stand'] for t in nxt if t-g['stand']<8]
            k['ready' if ready else 'cooling','used' if used else 'not used','boss in 90 s' if nb<90 else 'no boss']+=1
            if ready and not used: rows.append((g['n'],round(nb),round(nxt[0]-g['stand']) if nxt else None))
        print('   logs by readiness',dict(k)); print('   ready, not cast by 8 s after: (creatures, next boss s, next cast s)',rows)
