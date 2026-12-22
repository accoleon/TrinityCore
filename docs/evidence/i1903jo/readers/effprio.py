"""effprio.py LABEL=PKL[,PKL].. : Starvation Effigies of the first gather (summoned -5 to +90 s, party with at most one member dead): life, finished
Insatiable Hunger casts, damage by member, and each member's share of single-target casts on it while a Spirit and an Effigy stand within 9 yd of the
caster (the same abilities and distance as the pooled references' reader)."""
import sys; sys.path.insert(0,'rd')
from common import *
import bisect
ST={'Arms':{163201,281000,260798,12294,7384,1464,6552,5308,1269383,845},'Feral':{22568,391888,5221,441585,1822,441584},'Outlaw':{315341,2098,193315,185763,441776,8676,430023},'tank':{100780,205523}}
ST['Arms']-={6552,845}; ST['Feral']-={1822,391888}
def at(v,t):
    i=bisect.bisect_right(v,(t,1e9,1e9))-1
    for j in (i,i+1):
        if 0<=j<len(v) and abs(v[j][0]-t)<1.5: return v[j]
def one(P):
    dead=sorted(t for t,m,_ in P.get('deaths',[]) if t>-30); cut=dead[1] if len(dead)>1 else 200
    pos=C.defaultdict(list)
    for t,m,x,y in P['pos']: pos[m].append((t,x,y))
    for v in pos.values(): v.sort()
    sp=C.defaultdict(list)
    for t,d,U in P['pack']:
        for u in U:
            if u[0]==str(SPIRIT): sp[0].append((t,float(u[1]),float(u[2])))
    E={}
    for t,y,e,g,s,d in P['enemy']:
        if e==EFFIGY and s==1238801:
            z=E.setdefault(int(g) if isinstance(g,str) else g,dict(beg=[],fin=[],xy=None))
            if y=='enemy_cast_begin': z['beg'].append(t); z['xy']=(d['caster_x'],d['caster_y'])
            else: z['fin'].append(t)
    dm=C.defaultdict(list)
    for x in P['done']:
        if x[4]==EFFIGY: dm[int(x[5].split("-")[-1],16) if isinstance(x[5],str) else x[5]].append(x)
    summ=sorted(t for t,y,e,g,s,d in P['enemy'] if e==SPIRIT and s==1238760 and y=='enemy_cast')
    out=[]; cs=C.defaultdict(C.Counter)
    for g in set(E)|set(dm):
        z=E.get(g,dict(beg=[],fin=[],xy=None)); v=sorted(dm.get(g,[]))
        f=min([v[0][0]] if v else [99e9]) if not z['beg'] else min(z['beg'][0], v[0][0] if v else 1e9)
        s=[t for t in summ if t<=f+.3]; born=s[-1] if s else f
        if not -8<=born<=90 or born>cut-2: continue
        k=[x[0] for x in v if x[6]]; end=k[0] if k else None
        last=end or max([x[0] for x in v]+z['beg']+z['fin']+[born])
        cen=end is None or end>cut
        if cen and last>cut: last=cut
        ta=at(pos['tank'],born+2); yd=((ta[1]-z['xy'][0])**2+(ta[2]-z['xy'][1])**2)**.5 if ta and z['xy'] else None
        by=C.Counter()
        for x in v: by[x[1]]+=x[3]
        out.append(dict(born=born,life=last-born,cen=cen,fin=sum(t<=min(last+.1,cut) for t in z['fin']),yd=yd,by=by))
        if z['xy']:
            for t,m,sid,te,_,_ in P['casts']:
                if m in ST and sid in ST[m] and born<=t<=last:
                    p=at(pos[m],t); q=at(sp[0],t)
                    if not p or not q: continue
                    if ((p[1]-z['xy'][0])**2+(p[2]-z['xy'][1])**2)**.5>9 or ((p[1]-q[1])**2+(p[2]-q[2])**2)**.5>9: continue
                    cs[m]['n']+=1; cs[m][te]+=1
    return out,cs
def show(n,A,S,det):
    L=sorted(a['life'] for a in A); k=[a for a in A if not a['cen']]
    fin=C.Counter(min(a['fin'],3) for a in A)
    print(f"{n:22} Effigies {len(A):3} killed {len(k):3} life median {med([a['life'] for a in k]) or 0:5.1f} p75 {sorted(a['life'] for a in k)[int(.75*len(k))] if k else 0:5.1f}  finished casts 0/1/2/3+ {fin[0]}/{fin[1]}/{fin[2]}/{fin[3]}  yd from the tank 2 s after the summon {med([a['yd'] for a in A if a['yd'] is not None]) or 0:.1f}, over 10 yd {sum((a['yd'] or 0)>10 for a in A)}")
    T=C.Counter()
    for a in A: T.update(a['by'])
    tot=sum(T.values()) or 1
    print("    damage on it: "+" ".join(f"{m} {100*T[m]/tot:.0f}%" for m in ORDER)+"   single-target casts with both within 9 yd, on it / Spirit / other: "+"  ".join(f"{m} {S[m]['n']}: {100*S[m][EFFIGY]/max(1,S[m]['n']):.0f}/{100*S[m][SPIRIT]/max(1,S[m]['n']):.0f}/{100*(S[m]['n']-S[m][EFFIGY]-S[m][SPIRIT])/max(1,S[m]['n']):.0f}%" for m in ('Outlaw','Feral','tank','Arms')))
for a in sys.argv[1:]:
    if a=='-v': continue
    n,fs=a.split('='); A=[];S=C.defaultdict(C.Counter)
    for f in fs.split(','):
        for s,P in pickle.load(open(f,'rb')).items():
            o,c=one(P); A+=o
            if '-v' in sys.argv: print('  ',s,[(round(x['born'],1),round(x['life'],1),'cut' if x['cen'] else 'dead',x['fin'],round(x['yd'] or -1)) for x in sorted(o,key=lambda x:x['born'])])
            for m in c: S[m].update(c[m])
    show(n,A,S,0)
