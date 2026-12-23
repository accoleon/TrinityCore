"""causes.py PICKLES [parties]: every stretch of 5 s and more in which no member hits a creature, each of its seconds by what kept the tank (the hold open in that second, else walking,
else standing), and for the walked seconds the last answer of the next pull beside the fight (Group.pull.leftover) before the stretch. Then the sums per key."""
import sys,pickle,math,bisect,re,collections as C
import mj
def holds(ev,tk,mem,end):
    """[(a,b,name)] of the tank's holds"""
    H=[];op={}
    def on(k,t): op.setdefault(k,t)
    def off(k,t,nm=None):
        if k in op: H.append((op.pop(k),t,nm or k))
    dead={}
    for e in ev:
        t,g,f,y,d=e[:5]; r=d.get('result')
        if f=='death' and y=='died': dead[g]=t
        if f=='death' and y=='revived' and g in dead: H.append((dead.pop(g),t,'member dead'))
        if g!=tk: continue
        if f=='shelter' and y=='phase':
            if r=='seek': on('wind',t); off('wind gate',t)
            else: off('wind',t)
        elif f=='shelter' and y=='leave':
            if r=='hold': on('wind gate',t)
            else: off('wind gate',t)
        elif f=='lead' and y=='regroup':
            if r=='holding': on('regroup '+d.get('hold','?'),t)
            elif r in('gathered','gave_up'):
                for k in [k for k in op if k.startswith('regroup')]: off(k,t)
        elif f=='pull' and y=='healer_hold':
            if r=='held': on('healer mana',t)
            else: off('healer mana',t)
        elif f=='pull' and y in('patrol_pass','patrol_wait'):
            if r in('holds','begin'): on('patrol '+y[7:],t)
            else: off('patrol '+y[7:],t)
        elif f=='pull' and y=='prepull':
            if r=='started': on('boss prepull',t)
            else: off('boss prepull',t)
        elif f=='pull' and y=='pull' and r=='pulling':
            for k in [k for k in op if k.startswith('regroup') or k=='wind gate']: off(k,t)
    for k,t in op.items(): H.append((t,min(end,t+60),k))
    return H
PR=['member dead','wind','wind gate','healer mana','patrol pass','patrol wait','boss prepull','regroup walk','regroup pull']
def run(P,show=True):
    ev=P['ev'];tk=next(g for g in P['mem'] if mj.role(P['mem'][g])=='tank'); end=next((e[0] for e in ev if e[3]=='keystone_complete'),2500)
    done=sorted({e[0] for e in ev if e[2]=='damage' and e[3]=='done' and e[4].get('target_entry') and e[0]<end}); H=holds(ev,tk,P['mem'],end)
    pos=[(e[0],e[5],e[6]) for e in ev if e[1]==tk and e[5] is not None]; pt=[p[0] for p in pos]
    lf=[(e[0],e[4]) for e in ev if e[2]=='pull' and e[3]=='leftover']; bo=[(x[2],x[0]) for x in P['enc'] if x[2]]
    tot=C.Counter(); st=[]
    for a,b in zip([0]+done,done+[end]):
        if b-a<5: continue
        k=C.Counter()
        for i in range(int(a),int(b)):
            h=[n for x,y,n in H if x-0.5<=i+.5<y]
            i0=max(0,bisect.bisect_right(pt,i+.2)-1);i1=min(len(pt)-1,bisect.bisect_left(pt,i+.8)); u,w=pos[i0],pos[i1]
            v=math.dist(u[1:],w[1:])/max(.5,w[0]-u[0]) if w[0]-u[0]<20 else 0
            n=min(h,key=PR.index) if h else None
            if n in(None,'regroup walk','regroup pull','wind','wind gate','boss prepull') and v>2.5: n=('walk' if n is None else 'walk') 
            k[n or 'stand']+=1
        after=next((n for t,n in bo if abs(t-a)<3),None)
        why='start' if a<5 else 'after '+after if after else ''
        if not why:
            q=[d for t,d in lf if a-40<=t<=a+1 and d.get('result')=='refused' and ':' in str(d.get('why'))]; q2=[d for t,d in lf if a-40<=t<=a+1 and d.get('result')=='refused' and d.get('why')!='not_asked']
            d=(q or q2 or [None])[-1]; lr=[d2.get('result') for t,d2 in lf if a-12<=t<=a+1 and d2.get('result') in('overlap','joined','no_pull','overlap_long')]
            why=(','.join(lr[-1:])+' ' if lr else '')+(f"{d['why']} {d.get('beside_yd',0):.0f}yd" if d else 'none')
        tot.update({(n if n!='walk' else 'walk '+re.sub(r'\d+:','',re.sub(r' \d+yd','',why)) ):v for n,v in k.items()}); st.append((a,b,k,why))
        if show: print(f"  {P['s']} {a:.0f}-{b:.0f} {b-a:.0f} s | "+', '.join(f'{n} {v}' for n,v in k.most_common())+' | '+why)
    return tot,st
if __name__=='__main__':
    T={}
    for P in mj.load(sys.argv[1],sys.argv[2].split(',') if len(sys.argv)>2 else None):
        T[P['s']],_=run(P)
    ks=sorted({k for t in T.values() for k in t},key=lambda k:-sum(t[k] for t in T.values()))
    print('cause | '+' | '.join(T)+' | sum')
    for k in ks: print(k,'|',' | '.join(str(T[s][k]) for s in T),'|',sum(T[s][k] for s in T))
    print('all | '+' | '.join(str(sum(t.values())) for t in T.values()))
