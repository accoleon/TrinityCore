"""held.py logs|SET...: every hold in a Glacial Tomb from the first Terra Rumbler's fight (or the window's begin) to the Avatar of Determination's death, one shape for logs and archives.
Per hold of a member but the healer: seconds, yards to tank and healer at its begin and at most, seconds over 40 yd from the healer, whether the tank walked off (grew its distance by 10 yd and more),
the creatures first struck or striking while it held or in the 10 s after, freeing cast. -v prints each hold of over 3 s, or over 40 yd from the healer, or with a new creature.
Writes the rows to rows-SET.pkl for `sum.py`."""
import sys,math,pickle,json,glob,bisect,collections as C,statistics as st
W='/home/accoleon/wowmidnight-runtime/i1903xe-work/'
PRISON=246591;AV=241869
FREE={1044:'Freedom',58875:'Spirit Walk',116841:'Lust',212552:'Wraith Walk',227847:'Bladestorm',446035:'Bladestorm',100:'Charge',1856:'Vanish',31224:'Cloak',642:'Bubble',1953:'Blink',768:'Cat',5487:'Bear',781:'Disengage',45438:'Ice Block',20589:'Escape Artist',53271:'Masters Call',47585:'Dispersion',186265:'Turtle',48020:'Teleport'}
def at(v,ks,t,gap=4):
    i=bisect.bisect(ks,t);a=v[i-1] if i else None;b=v[i] if i<len(v) else None
    if a and t-a[0]>gap: a=None
    if b and b[0]-t>gap: b=None
    if a and b:
        f=(t-a[0])/max(1e-6,b[0]-a[0]);return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f,a[3]*100/max(1,a[4])
    a=a or b;return (a[1],a[2],a[3]*100/max(1,a[4])) if a else None
def sets(a):
    if a=='logs':
        L=json.load(open(W+'logs/logs.json'))
        for p in sorted(glob.glob(W+'logs/log-*.pkl')):
            r=p[-12:-4];S=pickle.load(open(p,'rb'));R=pickle.load(open(W+f'logs/root-{r}.pkl','rb'));H=C.defaultdict(list);on={}
            for t,ty,g,ab in sorted(R['root']):
                if ty=='applydebuff': on.setdefault(g,t)
                elif ty=='removedebuff' and g in on: H[g].append((on.pop(g),t))
            yield f'{r}+{L[r][0]}',S,H,[(c[0],c[1],c[2],c[3]) for c in S['casts'] if c[2] in FREE]
    else:
        for S in pickle.load(open(W+f'keys-{a}.pkl','rb')):
            H=C.defaultdict(list);on={}
            dead=C.defaultdict(list)
            for t,g in S['dead']: dead[g].append(t)
            for x in S['ev']:
                if x[3]=='hazard' and x[4].get('what') in('root_held','root_ended'):
                    if x[4]['what']=='root_held': on.setdefault(x[1],x[0])
                    elif x[1] in on: H[x[1]].append((on.pop(x[1]),x[0]))
            for g,t in on.items(): H[g].append((t,next((d for d in dead[g] if d>=t),t+1)))
            yield a+'-'+S['label'],S,H,[(x[0],x[1],x[4]['spell'],x[4]['target_guid']) for x in S['ev'] if x[3]=='root_free' and x[4]['cast_result']==0]
def rows(a):
    out=[];n=0
    for lab,S,H,F in sets(a):
        n+=1;P=S['pos'];ks={g:[x[0] for x in P.get(g,[])] for g in S['members']};q=lambda g,t:at(P.get(g,[]),ks[g],t)
        T,he=S['tank'],S['healer'];first={};ent={}
        for r in S['dealt']: 
            if r[2] not in first or r[0]<first[r[2]]: first[r[2]]=r[0];ent[r[2]]=r[3]
        for r in S['taken']:
            if r[3] and r[2] not in S['members'] and (r[2] not in first or r[0]<first[r[2]]): first[r[2]]=r[0];ent[r[2]]=r[3]
        av=[r[0] for r in S['dealt'] if r[3]==AV];end=max(av) if av else S['to']
        nm=lambda u:str((S['unit'].get(u) or (0,'?'))[1])
        news=sorted((t,u) for u,t in first.items() if ent[u] not in(PRISON,0))
        for g,v in H.items():
            for a0,b0 in v:
                if a0>end or a0<S['from']-1: continue
                D=[]
                k=0
                while a0+k*.25<=b0:
                    t=a0+k*.25;p,pt,ph=q(g,t),q(T,t),q(he,t);D.append((t,math.dist(p[:2],pt[:2]) if p and pt else None,math.dist(p[:2],ph[:2]) if p and ph else None,p[2] if p else None));k+=1
                dt=[x[1] for x in D if x[1] is not None];dh=[x[2] for x in D if x[2] is not None];hp=[x[3] for x in D if x[3] is not None]
                pt0,pt1=q(T,a0),q(T,b0)
                fr=[(round(c[0]-a0,1),S['members'][c[1]][1],FREE.get(c[2],c[2]),c[1]==g) for c in F if a0-.2<=c[0]<=b0+.4 and (c[3]==g or c[1]==g)]
                nw=[(round(t-a0,1),nm(u),t<=b0) for t,u in news if a0+.3<=t<=b0+10]
                run=best=0
                for x in D: run=run+.25 if x[2] is not None and x[2]>40 else 0;best=max(best,run)
                out.append(dict(run=lab,t=a0,end=b0,s=b0-a0,g=g,spec=S['members'][g][1],role=S['members'][g][2],yt=dt[0] if dt else None,yh=dh[0] if dh else None,mt=max(dt,default=None),mh=max(dh,default=None),et=dt[-1] if dt else None,
                    far=best,walk=math.dist(pt0[:2],pt1[:2]) if pt0 and pt1 else None,hp0=hp[0] if hp else None,hpmin=min(hp,default=None),free=fr,new=nw,dead=any(q_==g and a0<=d<=b0+3 for d,q_ in S['dead']),av=bool(av) and a0>=min(av)))
    return n,out
def nx(a): return '-' if a is None else '%.0f'%a
if __name__=='__main__':
    V='-v' in sys.argv
    for a in [x for x in sys.argv[1:] if x!='-v']:
        n,O=rows(a);pickle.dump((n,O),open(W+f'rows-{a}.pkl','wb'));M=[r for r in O if r['role']!='healer' and r['role']!='tank'];H=[r for r in O if r['role']=='healer'];K=[r for r in O if r['role']=='tank']
        L=[r for r in M if r['s']>3]
        md=lambda v:'%.1f'%st.median(v) if v else '-'
        print('=====',a,'fights',n,'| holds dealers',len(M),'tank',len(K),'healer',len(H),'| seconds held median',md([r['s'] for r in M]),'p90 %.1f'%sorted(r['s'] for r in M)[int(.9*len(M))],'| over 3 s',len(L))
        print('   to healer at begin median',md([r['yh'] for r in M if r['yh'] is not None]),'over 40:',sum((r['yh'] or 0)>40 for r in M),'; over 40 for over 3 s:',sum(r['far']>3 for r in M),'| to tank at begin median',md([r['yt'] for r in M if r['yt'] is not None]),'over 40:',sum((r['yt'] or 0)>40 for r in M))
        far=[r for r in M if (r['yt'] or 0)>25];
        print('   tank grew its distance by 10 yd and more during a hold of over 2 s:',sum((r['mt'] or 0)-(r['yt'] or 0)>=10 for r in M if r['s']>2),'of',sum(r['s']>2 for r in M),'| came back 10 yd and more, held over 25 yd off:',sum(r['et'] is not None and r['mt']-r['et']>=10 for r in far),'of',len(far))
        print('   holds with a new creature struck while held',sum(any(x[2] for x in r['new']) for r in M),'| in the 10 s after its end only',sum(any(not x[2] for x in r['new']) and not any(x[2] for x in r['new']) for r in M),'| freed by',C.Counter((r['free'][0][2],'own' if r['free'][0][3] else 'by '+str(r['free'][0][1])) for r in M if r['free']).most_common(8),'by nobody',sum(not r['free'] for r in M),'| dead',sum(r['dead'] for r in M))
        if V:
            for r in sorted(M,key=lambda r:(r['run'],r['t'])):
                if r['far']>1 or (r['mt'] or 0)>40 or any(x[2] for x in r['new']) and (r['mt'] or 0)>25: print('    ',r['run'],'%.1f'%r['t'],r['spec'],'%.1f s'%r['s'],'tank %s>%s(%s) healer %s(%s)'%(nx(r['yt']),nx(r['et']),nx(r['mt']),nx(r['yh']),nx(r['mh'])),'far %.1f'%r['far'],'tank walk',nx(r['walk']),'hp %s min %s'%(nx(r['hp0']),nx(r['hpmin'])),r['free'],[x[:2] for x in r['new'] if x[2]][:4],'AV' if r['av'] else '','DEAD' if r['dead'] else '')
