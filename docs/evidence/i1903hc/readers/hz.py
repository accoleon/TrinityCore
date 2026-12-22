"""hz.py PKL...: +24, before The Hoardmonger: first deaths per 30 s by the creatures standing beside a Spirit of Hunger and by how it came into the fight; then every Spirit fight."""
import pickle,sys,collections as C,math,statistics as st
FEAST=1238687
F=[]
for f in sys.argv[1:]:
    for k in pickle.load(open(f,'rb')).values():
        if k['level']==24:F.append((f.split('/')[-1][:6],k))
E=C.Counter();S=C.Counter();sp=[]
for f,k in F:
    cr={}
    for src in('damage.done',):
        for t,g,d in k['rows'][src]:
            if not d['target_entry'] or d['target_entry'] in(254923,254924):continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None));c['b']=t
            if d['killed']:c['dead']=t
    boss=min([c['a'] for c in cr.values() if c['e']==241812],default=9e9)
    for g,c in cr.items():
        if not c['dead'] and c['b']-c['a']<3:c['b']=c['a']
    dt=sorted(t for t,_,_ in k['rows'].get('death.died',[]))
    al=lambda t:[c for c in cr.values() if c['a']<=t<=(c['dead'] or c['b'])]
    # a first death: none in the 60 s before
    fd=[t for i,t in enumerate(dt) if i==0 or t-dt[i-1]>60]
    lastd=-99
    end=min(boss,max(c['b'] for c in cr.values()))
    for s in range(int(end)):
        if any(s-60<t<=s for t in dt):continue
        a=al(s);n=sum(1 for c in a if c['e'] not in(245567,245855));h=any(c['e']==245855 for c in a)
        if not n and not h:continue
        b=0 if n<=2 else 1 if n<=5 else 2 if n<=8 else 3 if n<=11 else 4
        S[b,h]+=1
    for t in fd:
        if t>=end:continue
        a=al(t-1);n=sum(1 for c in a if c['e'] not in(245567,245855));h=any(c['e']==245855 for c in a);b=0 if n<=2 else 1 if n<=5 else 2 if n<=8 else 3 if n<=11 else 4
        E[b,h]+=1
    for c in sorted((c for c in cr.values() if c['e']==245855 and c['a']<boss),key=lambda c:c['a']):
        a=c['a'];z=c['dead'] or c['b']
        o=[x for x in cr.values() if x is not c and x['e'] not in(245567,)]
        lead=a-min([x['a'] for x in o if x['a']<=a<=(x['dead'] or x['b'])],default=a)
        n0=sum(1 for x in o if x['a']<=a+8 and (x['dead'] or x['b'])>a)
        others=[t for t in dt if a<=t<=z]
        if any(a-60<t<a for t in dt):continue
        sp.append((f,k['name'],a,lead,n0,z-a,bool(c['dead']),others[0]-a if others else None,len(others)))
N=['0-2','3-5','6-8','9-11','12+']
for h in(False,True):print('with a Spirit' if h else 'no Spirit',' | '.join('%s others: %d/%d s = %.0f%% in 30 s'%(N[b],E[b,h],S[b,h],100*(1-math.exp(-30*(E[b,h]+.5)/(S[b,h]+30)))) for b in range(5)))
G=C.defaultdict(list)
for s in sp:
    G['with the fight (at most 12 s after its start)' if s[3]<=12 else 'later',('0-2' if s[4]<=2 else '3-5' if s[4]<=5 else '6-8' if s[4]<=8 else '9+')].append(s)
    print(s[0],s[1],'at %.0f, %.0f s into the fight, %d others, lives %.0f%s, first death %s, deaths %d'%(s[2],s[3],s[4],s[5],'' if s[6] else ' (not killed)','%.0f'%s[7] if s[7] is not None else '-',s[8]))
for g,v in sorted(G.items()):print(g,'n',len(v),'with a death',sum(1 for s in v if s[8]),'deaths',sum(s[8] for s in v),'life of the killed, median %.0f'%st.median([s[5] for s in v if s[6]] or [0]))
