"""fd.py TAG LEVEL: per Feast and living member other than the tank: health at its start, healing received, defensives, effigy; the deaths row by row, then dead beside alive beside the logs."""
import sys,statistics as S,bisect; from norm import *; from feasts import hoard
F,Z,EF,SP,HUN=1238725,1238439,245567,245855,1238801
DEF={1:{118038:8,386208:0,97462:10,23920:5},4:{1966:6,31224:5,5277:10,185311:4},7:{108271:12},2:{498:8,642:8,633:0,471195:0},11:{22812:12,61336:6,22842:3},10:{},6:{},12:{198589:10,196718:8}}
q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else float('nan')
def side(r,heal,cast):
    """heal: (t,healer,target,spell,eff,hp%,max) ; cast (t,member,spell)"""
    H=hoard(r); out=[]
    hp=C.defaultdict(list)
    for x in r['T']:
        if x[8] is not None and x[9]: hp[x[1]].append((x[0],x[8] if r['name'][:2] in('ks','ky','jx') else 100*x[8]/x[9],x[9]))
    for x in heal:
        if x[6]: hp[x[2]].append((x[0],x[5],x[6]))
    for v in hp.values(): v.sort()
    def at(p,t):
        v=hp[p]; i=bisect.bisect_right(v,(t,1e9,0))-1
        return v[i] if i>=0 else (t,100,0)
    top={p:q([x[2] for x in v],.9) for p,v in hp.items()}
    fc=[b for b in r['B'] if b[3]==1238687 and b[0]<H]
    efs=[(min(x[0] for x in v),k,r['killed'].get(k) or max(x[0] for x in v),k in r['killed']) for k,v in r['don'].items() if k[0]==EF]
    efc=[(b[0],b[2]) for b in r['C'] if b[3]==1238760]
    for t,e,u,s,_ in fc:
        dead={d[1]:d[0] for d in r['D'] if t-60<d[0]<=t}
        rev={g for tt,g,w,k in r.get('raw',{}).get('died',[]) if w=='revived' and g in dead and dead[g]<tt<t}
        for p,ro in r['role'].items():
            if ro=='tank' or (p in dead and p not in rev): continue
            tk=[x for x in r['T'] if x[1]==p and x[4]==F and x[3]==u and t+1<x[0]<t+7.6]
            if not tk: continue
            d=[y for y in r['D'] if y[1]==p and t<y[0]<=t+7.2]; te=d[0][0] if d else t+6.6
            a=at(p,t+.05); hl=[x for x in heal if x[2]==p and t<x[0]<=te]
            ef=[x for x in efs if x[0]-1<t+1.6 and x[2]>t]; 
            cs=[c for tt,g,c in cast if g==p and t-12<tt<=te and c in DEF[r['cls'][p]] and tt+max(DEF[r['cls'][p]][c],1)>t+1]
            alive=sum(1 for z in r['role'] if z not in dead or z in rev)
            out.append(dict(run=r['name'],t=t,p=p,cls=r['cls'][p],hp0=a[1],mx=a[2] or tk[0][9],top=top.get(p,0),n=len(tk),lost=sum(x[5] for x in tk),ab=sum(x[6] for x in tk),raw=sum(x[7] for x in tk),oth=sum(x[5]+x[6] for x in r['T'] if x[1]==p and t<x[0]<=te and x[4]!=F),b8=sum(x[5]+x[6] for x in r['T'] if x[1]==p and te-8<=x[0]<=te and x[4]!=F),heal=sum(x[4] for x in hl),selfh=sum(x[4] for x in hl if x[1]==p),healer=sum(x[4] for x in hl if x[1]!=p),ef=len(ef),efage=[round(t-x[0],1) for x in ef],defs=set(cs),died=bool(d),dt=(d[0][0]-t) if d else None,ks=d[0][2] if d else None,alive=alive,lowmin=min([100*0+z[1] for z in hp[p] if t<z[0]<=te] or [a[1]])))
    return out
def load(tag,lvl):
    A=[]
    if tag=='logs':
        for r in logs():
            D=pickle.load(open(f"{sys.path[0]}/{r['name']}_fr.pkl",'rb')); s0=D['s0']; tm=lambda e:(e['timestamp']-s0)/1e3
            own={a['id']:a.get('petOwner') for a in D['actors'].values()}
            heal=[(tm(e),own.get(e.get('sourceID')) or e.get('sourceID'),e['targetID'],e['abilityGameID'],e.get('amount') or 0,100*e['hitPoints']/e['maxHitPoints'] if e.get('resourceActor')==2 and e.get('maxHitPoints') else 0,e.get('maxHitPoints') if e.get('resourceActor')==2 else 0) for e in D['HealingF'] if e['type']=='heal' and e.get('targetID') in r['role']]
            cast=[(tm(e),e['sourceID'],e['abilityGameID']) for e in D['CastsF'] if e['type']=='cast']; r['fr']=(heal,cast); A.append((r,side(r,heal,cast)))
    else:
        for r in ours(tag):
            if r['level']!=lvl: continue
            n2={n:g for g,n in r['names'].items()}; raw=r['raw']
            heal=[(t,g,n2.get(x),s,e,100*h/max(1,m),m) for t,g,x,s,e,o,a,h,m in raw['heal']]; cast=[(t,g,int(s or 0)) for t,g,s,x,y in raw['cast']]+[(t,g,d['spell']) for t,g,y,d in raw['dfb'] if y=='defensive_order' and d.get('what')!='refused']; r['fr']=(heal,cast); A.append((r,side(r,heal,cast)))
    return A
if __name__=='__main__':
    def show(n,V):
        if not V: return
        f=lambda k:' '.join('%.2f'%q([k(m) for m in V],p) for p in(.25,.5,.75))
        print(f"  {n:10} n {len(V):4} | hp0% {f(lambda m:m['hp0'])} | max/own top {f(lambda m:m['mx']/max(1,m['top']))} | ticks {S.mean(m['n'] for m in V):.1f} | (lost+abs)/tick k {S.median((m['lost']+m['ab'])/m['n'] for m in V)/1e3:.0f} abs {S.mean(m['ab']/m['n'] for m in V)/1e3:.0f} | healed/s % {f(lambda m:100*m['heal']/m['mx']/(m['dt'] or 6.6))} (self {S.mean(100*m['selfh']/m['mx']/(m['dt'] or 6.6) for m in V):.1f}) | other dmg % {f(lambda m:100*m['oth']/m['mx'])} | with a defensive {S.mean(bool(m['defs']) for m in V):.2f} | effigies {S.mean(m['ef'] for m in V):.2f} | lowest {f(lambda m:m['lowmin'])}")
    for a in sys.argv[1:]:
        tag,lvl=a.split(':'); V=[m for r,s in load(tag,int(lvl)) for m in s]; print('==',a)
        show('all',V); show('alive',[m for m in V if not m['died']]); show('died',[m for m in V if m['died']]); show('died F',[m for m in V if m['died'] and m['ks']==F])
        for c in sorted({m['cls'] for m in V}): show(f'class {c}',[m for m in V if m['cls']==c])
        if tag!='logs':
            for m in V:
                if m['died']: print(f"   {m['run']} {m['t']:6.0f}+{m['dt']:.1f} c{m['cls']} by {m['ks']} hp0 {m['hp0']:.0f} max {m['mx']/1e3:.0f}/{m['top']/1e3:.0f} ticks {m['n']} lost {m['lost']/1e3:.0f} abs {m['ab']/1e3:.0f} other {m['oth']/1e3:.0f} healed {m['heal']/1e3:.0f} def {sorted(m['defs'])} alive {m['alive']} effigy {m['efage']}")
