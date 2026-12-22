import g,math,statistics as S,collections as C
g.FILES=[(x,x+'.pkl') for x in('p50','p5','p6','c1','c2','c3')]
TAG={11000510,11000513,11000527,11000506,11000522}
OWN={11000528,11000508,11000539}
out=C.defaultdict(list)
for q in g.gathers(2):
    R=q['R'];tk=q['tank'];b=[(t,d) for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1]
    if not b: continue
    t0=b[0][0];sp=[d for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='stand_plan' and t0<=t<t0+3]
    if not sp or not sp[0]['tags']: continue
    st=(sp[0]['x'],sp[0]['y'])
    ch=[(t-t0,d) for t,gg,k,x,y,d in R if k=='pull.chain' and t0<=t<t0+60]
    reg=next((t for t,d in ch if d['result']=='regroup'),None);stand=next((t for t,d in ch if d['result']=='stand'),None)
    if reg is None: continue
    tg=[(t,d['spawn_id']) for t,d in ch if d['result']=='target' and t<=reg]
    # the first target that is the tagger's, after which only the stand's own are left: its own legs were done then
    own=[i for i,(t,s) in enumerate(tg) if s not in TAG and s not in OWN]
    turn=next((t for t,s in tg[(own[-1]+1 if own else 0):] if s in TAG or s in OWN),reg)
    P=[(t-t0,x,y) for t,gg,k,x,y,d in R if gg==tk and x and t0<=t<t0+60]
    at=min(P,key=lambda p:abs(p[0]-turn));back=max(0,math.dist(at[1:],st)-8)/7.2   # median yards a second of the recorded walks back (sp.py)
    end=stand if stand else reg+12
    loss=lambda a,e:sum(100*d['health_removed']/d['max_hp'] for t,gg,k,x,y,d in R if gg==tk and k=='damage.taken' and a<=t-t0<e)
    key=q['run'] if q['i']==1 else q['run']+' second'
    r=(reg,turn,end,turn+back,loss(0,end),loss(0,turn)+min(loss(turn,end),(loss(turn,end)/max(.1,end-turn))*back))
    out[key].append(r)
    print(q['run'],q['party'],q['i'],'turned back %.1f, own legs done %.1f | at the stand %.1f, then %.1f | lost by the stand %.0f%%, then %.0f%%'%r)
for nm,sel in(('built on (p5, checks), first',['p5','c1','c2','c3']),('judged (p50, p6), first',['p50','p6']),('judged, second',['p5 second','p50 second','p6 second'])):
    r=[x for k in sel for x in out.get(k,[])]
    if r: print(nm,len(r),'median: turned back %.1f -> %.1f s, at the stand %.1f -> %.1f s, lost by the stand %.0f -> %.0f%%'%tuple(S.median(z[i] for z in r) for i in range(6)))
