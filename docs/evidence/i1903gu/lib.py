"""Party run 1 of i1903ea (/tmp/gk/<party>.pkl, extraction of ../i1903gk/extract.py): creature tracks of the
Spirit of Hunger, Earthwhisper Tender and Starvation Effigy from the 0.5 s `stand_pack` rows, tied to spawns by
damage and cast rows."""
import pickle,math,collections as C,bisect,statistics as st
PARTIES=["ta","tb","tc","td","te","tf","ua","ub","uc","ud","ue","uf"]
NAME={245855:'Spirit',245567:'Effigy',241814:'Tender'}
med=lambda v:round(st.median(v),1) if v else None
def level(p): return 24 if p[0]=='u' else 20   # checked by keys()
class P: pass
def load(n):
    d=pickle.load(open(f'/tmp/gk/{n}.pkl','rb')); o=P(); o.n=n; o.names=d['names']; o.hoard=d['hoard']
    o.tank=[g for g,x in d['names'].items() if x=='Viad'][0]
    o.rows=[];o.first={};o.last={};o.dead={};o.entry={};o.casts=C.defaultdict(list);o.deaths=[];o.kick=[];o.ev=d['ev'];o.stand=[]
    o.hits=C.defaultdict(list)
    for t,g,k,x,y,p in d['ev']:
        if k=='pull/stand_pack':
            u=[]
            for s in p['units'].split(';'):
                a=s.split(':'); u.append((int(a[0]),float(a[1]),float(a[2]),int(a[3]),a[4]))
            o.rows.append((t,p,u))
        elif k=='damage/done' and p.get('target_entry'):
            q=p['target_guid']; o.entry[q]=p['target_entry']; o.first.setdefault(q,t); o.last[q]=t; o.hits[q].append((t,g,p))
            if p['killed']: o.dead[q]=t
        elif k in('timeline/enemy_cast_begin','timeline/enemy_cast'): o.casts[(p['caster_entry'],p['caster_guid'])].append((t,k[-5:]=='begin',p))
        elif k=='death/died': o.deaths.append((t,g))
        elif k=='rotation/interrupt_outcome': o.kick.append((t,g,p))
        elif k=='pull/stand': o.stand.append((t,p))
    return o
def tracks(o,entry):
    """[(guid, [(t, x, y, tank distance, hp, kind, row)])]: nearest-place matching of one row to the next, ended by the
    spawn's death; a track takes the guid whose first hit to death covers it best, casts at its place counting ten."""
    T=[]
    for t,p,u in o.rows:
        U=[a for a in u if a[0]==entry]; used=set()
        for tr in sorted((x for x in T if t-x[-1][0]<4),key=lambda x:-x[-1][0]):
            L=tr[-1]; best=None
            for i,a in enumerate(U):
                if i in used: continue
                d=math.hypot(a[1]-L[1],a[2]-L[2])
                if d<=12*(t-L[0])+3 and a[3]<=L[4]+25:
                    c=d+abs(a[3]-L[4])*.3
                    if best is None or c<best[0]: best=(c,i)
            if best: used.add(best[1]); a=U[best[1]]; tr.append((t,a[1],a[2],math.hypot(a[1]-p['tank_x'],a[2]-p['tank_y']),a[3],a[4],p))
        for i,a in enumerate(U):
            if i not in used: T.append([(t,a[1],a[2],math.hypot(a[1]-p['tank_x'],a[2]-p['tank_y']),a[3],a[4],p)])
    G=[g for g,e in o.entry.items() if e==entry]; cand=[]
    for i,tr in enumerate(T):
        for g in G:
            a,b=o.first[g]-6,o.dead.get(g,o.last[g])+1
            ov=sum(a<=r[0]<=b for r in tr); 
            if ov<.6*len(tr): continue
            sc=ov; low=int(g.rsplit('-',1)[1],16)
            for ct,_,cp in o.casts.get((entry,low),[]):
                if 'caster_x' not in cp: continue
                r=min(tr,key=lambda z:abs(z[0]-ct))
                if abs(r[0]-ct)<.8: sc+=10 if math.hypot(r[1]-cp['caster_x'],r[2]-cp['caster_y'])<4 else -10
            if g in o.dead: sc+=8 if abs(tr[-1][0]-o.dead[g])<1 else 0
            cand.append((sc,i,g))
    out={}; seenI=set()
    for sc,i,g in sorted(cand,reverse=True):
        if i in seenI: continue
        if g in out and any(not(T[i][0][0]>r[-1][0] or T[i][-1][0]<r[0][0]) for r in out[g]): continue
        seenI.add(i); out.setdefault(g,[]).append(T[i])
    return {g:sorted(sum(v,[]),key=lambda r:r[0]) for g,v in out.items()}, sum(len(T[i]) for i in range(len(T)) if i not in seenI), sum(map(len,T))
