import pickle,glob,collections as C
R='/home/accoleon/wowmidnight-runtime/evidence/i1903pj/pk/'
out=C.defaultdict(C.Counter); rows=[]
for f in sorted(glob.glob(R+'*/*.pkl')):
    P=pickle.load(open(f,'rb')); m=P['mem']; ev=P['ev']; dd=C.Counter(e[1] for e in ev if (e[2],e[3])==('damage','done'))
    T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g]); act=C.defaultdict(list); hit=C.defaultdict(list)
    for e in ev:
        if (e[2],e[3])==('damage','done') and e[4].get('target_entry'): act[e[4]['target_entry']].append((e[0],e[4]['target_guid']))
        if (e[2],e[3])==('damage','taken') and e[4].get('source_entry'):
            act[e[4]['source_entry']].append((e[0],e[4]['source_guid']))
            if e[4]['spell']==0 or e[4]['spell']==1246847: hit[e[4]['source_guid']].append((e[0],m.get(e[1]),e[1]==T))
    for e in ev:
        if e[1]==T and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified') and e[4]['spell'] in(49576,56222) and e[4].get('target_entry'):
            t=e[0]-e[4].get('read_ms',300)/1000; g={x for a,x in act[e[4]['target_entry']] if t-4<a<t+6}
            if len(g)!=1: out[e[4]['spell']]['several']+=1; continue
            h=hit[next(iter(g))]
            on=[(round(a-t,2),w) for a,w,k in h if t+.2<a<t+6 and not k]; tk=[a for a,w,k in h if t+.2<a<t+6 and k]
            before=[w for a,w,k in h if t-3<a<=t+.2 and not k]
            out[e[4]['spell']]['one']+=1; out[e[4]['spell']]['member before']+=bool(before); out[e[4]['spell']]['strikes tank']+=bool(tk); out[e[4]['spell']]['strikes member']+=bool(on)
            if on: rows.append((f[-9:-4],round(t,1),e[4]['spell'],e[4]['target_entry'],e[4]['aura'] if 'aura' in e[4] else None,on[:3],[round(a-t,2) for a in tk][:2]))
for k,v in out.items(): print(k,dict(v))
for r in rows: print(r)
print('---')
D=[]
for f,t,sp,*_ in rows:
    P=pickle.load(open(R+f+'.pkl','rb'));m=P['mem']
    for e in P['ev']:
        if t-1.6<e[0]<t+3 and m.get(e[1])=='Blood' and (e[2] in('rotation','controller') and '49576' in str(e[4])[:60] or (e[2],e[3])==('target','assist')): print(f,round(e[0],2),e[3],str(e[4])[:330])
