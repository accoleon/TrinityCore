import json,pickle,glob,collections as C,os
R='/home/accoleon/wowmidnight-runtime/evidence/i1903pj/pk/'
E=json.load(open(R+'../eps2.json'))
tot=[];gap=[]
for f in sorted(glob.glob(R+'*/*.pkl')):
    k=f[len(R):-4]; P=pickle.load(open(f,'rb')); m=P['mem']
    dd=C.Counter()
    for e in P['ev']:
        if (e[2],e[3])==('damage','done'): dd[e[1]]+=1
    tanks=[g for g in m if m[g] in('Blood','Brewmaster') and dd[g]>500]
    T=max(tanks,key=lambda g:dd[g])
    bossopen=[(a[1],a[2]) for a in P['enc']]
    fa={};ft={};mh={}
    n=0
    for e in P['ev']:
        if (e[2],e[3])!=('damage','done'): continue
        g=e[4].get('target_guid','')
        if not g.startswith('Creature'): continue
        if any(a and b and a<=e[0]<=b for a,b in bossopen): continue
        c=g[-4:]
        if e[1]==T: ft.setdefault(c,e[0])
        elif dd[e[1]]>100: fa.setdefault(c,e[0]); 
    iv=[]
    for c,a in fa.items():
        t=ft.get(c,1e9)
        if t>a: gap.append(min(t-a,99)); iv.append((a,min(t,a+3)))
    iv.sort(); s=0;end=-1
    for a,b in iv:
        a=max(a,end)
        if b>a: s+=b-a; end=b
    tot.append((k,len(fa),len(iv),round(s,1)))
    for o in E:
        if o['key']==k and o['cause'][0] in '56':
            a=fa.get(o['cg']); t=ft.get(o['cg'])
            o['fa']=a and round(o['t0']-a,1); o['ft']=t and round(t-o['t0'],1)
print(*tot,sep='\n')
gap.sort(); n=len(gap); print('n',n,[round(gap[int(n*q)],2) for q in(.1,.25,.5,.75,.9)], sum(g<=3 for g in gap)/n)
for o in E:
    if o['cause'][0] in '56' and o['dmg']>.3: print(o['key'],o['t0'],o['c'],o['who'],o['cause'][:2],'%.2f'%o['dmg'],'party first hit before',o['fa'],'tank first hit after',o['ft'],o['died'])
print('--- heavy')
H={'Territorial Matriarch','Bonded Beasttamer','Spirit of Hunger','Ruthless Totemcaller'}
for cap in(3,8):
    out=[]
    for f in sorted(glob.glob(R+'*/*.pkl')):
        P=pickle.load(open(f,'rb')); m=P['mem']; dd=C.Counter(e[1] for e in P['ev'] if (e[2],e[3])==('damage','done'))
        T=max([g for g in m if m[g] in('Blood','Brewmaster')],key=lambda g:dd[g])
        fa={};ft={}
        for e in P['ev']:
            if (e[2],e[3])!=('damage','done') or e[4]['target'] not in H: continue
            c=e[4]['target_guid'][-4:]
            (ft if e[1]==T else fa).setdefault(c,e[0])
        iv=sorted((a,min(ft.get(c,1e9),a+cap)) for c,a in fa.items() if ft.get(c,1e9)>a); s=0;end=-1
        for a,b in iv:
            a=max(a,end)
            if b>a: s+=b-a; end=b
        out.append(round(s,1))
    print(cap,out,sum(out)/len(out))
