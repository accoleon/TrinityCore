"""Offline estimate over the recorded Blood keys: which runs of strikes on a member (tank alive and near, causes 4-7) the new rows reach.
TANK: from the creature joining to the run, a global the tank spent on another ability (or left free 1.5 s) while Blood Boil (2 charges, 7.5 s),
Death's Caress (2 charges, 6 s) or Death and Decay (15 s) was back and a rune was ready; the strike lands 0.4 s before the run or earlier.
DEALERS: the struck member's first damage on the creature came within 3 s of the pack's first join, while the tank's damage on more than half of the
joined living creatures was under 0.5 percent of their health in threat.
Creature distance is not recorded: 'near' is the cause reader's own test. A reached run counts as removed whole; no second-order effect is modelled."""
import json,pickle,collections as C
E=json.load(open('eps2.json')); by=C.defaultdict(list)
for o in E:
    if o['cause'][0] in '4567': by[o['key']].append(o)
OFF={47528,56222,49576,48707,49039,48743,48792,55233,20594,46585,48265,108199,1297761}; K={50842:(2,7.5),195292:(2,6.),43265:(1,15.)}
B=C.Counter(); N=C.Counter(); A=C.Counter(); DB=C.Counter(); keys={k for k in by}; blood=0; out=[]
def free(ca,s,t):
    n,cd=K[s]; ch=n; last=None
    for x,sp,_ in ca:
        if sp!=s or x>=t: continue
        if last is not None: ch=min(n,ch+(x-last)/cd)
        ch=max(0,ch-1); last=x
    return last is None or min(n,ch+(t-last)/cd)>=1
for k,os in sorted(by.items()):
    P=pickle.load(open('pk/%s.pkl'%k,'rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
    if m[T]!='Blood': continue
    blood+=1; join={}; ft={}; hp=C.Counter(); dead={}; hits=C.defaultdict(list); fw={}
    for e in ev:
        c=None
        if (e[2],e[3])==('pull','engaged'): c=e[4]['guid'][-4:]
        elif (e[2],e[3])==('damage','done'):
            c=e[4]['target_guid'][-4:]; hp[c]+=e[4]['amount']; fw.setdefault((m.get(e[1]),c),e[0])
            if e[4]['killed']: dead[c]=e[0]
            if e[1]==T: ft.setdefault(c,e[0]); hits[c].append((e[0],e[4]['amount']))
        elif (e[2],e[3])==('damage','taken') and e[4]['source_guid'].startswith('Creature'): c=e[4]['source_guid'][-4:]
        if c: join.setdefault(c,e[0])
    pct=lambda c,t: 1050*sum(a for x,a in hits[c] if x<t)/max(1,hp[c])
    ca=[(e[0]-e[4].get('read_ms',300)/1000,e[4]['spell'],e[4].get('runes_before')) for e in ev if e[1]==T and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified')]
    for o in os:
        s=o['t1']-o['t0']+2; c=o['cause'][0]; j=max(join.get(o['cg'],o['t0']),o['t0']-12); f=min(ft.get(o['cg'],1e9),o['t0']); why=''
        q=[x for x in ca if x[1] not in OFF and j<=x[0]<f]
        if c in '456':
            tries=[(x[0],x[2]) for x in q if x[1] not in K]
            prev=[x for x in ca if x[1] not in OFF and x[0]<=j]
            g=max(j+.3,(prev[-1][0]+1.5) if prev else 0); nxt=[x[0] for x in ca if x[1] not in OFF and x[0]>j]
            if (nxt[0] if nxt else 1e9)-g>=1: tries.append((g,None))
            for t,r in tries:
                if t+.4>=o['t0']: continue
                rr=r if r is not None else next((x[2] for x in reversed(ca) if x[0]<=t and x[2] is not None),0)
                if free(ca,50842,t) and t-j>=.8 or rr>=1 and (free(ca,195292,t) or free(ca,43265,t)): why='tank'; break
        if not why and c in '567':
            w=fw.get((o['who'],o['cg']))
            if w:
                pack=[u for u in join if w-15<join[u]<=w and dead.get(u,1e9)>w]; un=[u for u in pack if pct(u,w)<.5]
                if pack and len(un)*2>len(pack) and w-min(join[u] for u in pack)<3 and pct(o['cg'],w)<.5: why='dealers'
        B[c]+=s; DB[c]+=o['dmg']; N[c,why]+=1; A[c,why]+=s; out.append((c,k,o['t0'],o['c'],o['who'],round(s,1),why))
name={'4':'4 healer threat','5':'5 never struck','6':'6 struck under 3 s ago','7':'7 over the tank'}
print(blood,'Blood keys; seconds a key'); tb=ta=0
for c in '4567':
    r=B[c]-A[c,'tank']-A[c,'dealers']; tb+=B[c]; ta+=r
    print(name[c],'before %.2f'%(B[c]/blood),'reached by the tank %.2f (%d)'%(A[c,'tank']/blood,N[c,'tank']),'by the dealers wait %.2f (%d)'%(A[c,'dealers']/blood,N[c,'dealers']),'left %.2f (%d)'%(r/blood,N[c,'']))
print('total before %.2f left %.2f'%(tb/blood,ta/blood))
json.dump(out,open('../replay.json','w'))
