# seconds of combat with the victim out of melee while the tank is hit by melee (somebody is in reach), strikes per minute there, ready runes
import pickle,json,collections as C,bisect
D=pickle.load(open('no.pkl','rb')); O=pickle.load(open('dk.pkl','rb'))
for k,v in D.items():
    if k.startswith('log'): continue
    E=O[v['guid']]; I=[]; st=None
    for e in E:
        if e[2]=='spacing' and e[3]=='out_of_melee':
            d=json.loads(e[4])
            if d['what']=='out': st=e[0]
            elif st is not None: I.append((st,e[0])); st=None
    S=[i[0] for i in I]; f=lambda x:(lambda i:i>=0 and x<I[i][1])(bisect.bisect(S,x)-1)
    near=set(); strikes=0; casts=0; runes=[]; rp=[]
    for e in E:
        if not f(e[0]): continue
        if e[2]=='damage' and e[3]=='taken':
            d=json.loads(e[4])
            if d.get('spell')==0:
                for q in(-1,0,1): near.add(int(e[0]//1000)+q)
        if e[2]=='rotation' and e[3] in('cast_verified','cast_unverified'):
            d=json.loads(e[4]); casts+=1; strikes+=d['spell'] in(49998,206930,433895,195182); 
            if d.get('runes_before') is not None: runes.append(d['runes_before'])
            if 'power_before' in d: rp.append(d['power_before']/10)
    T=sum(b-a for a,b in I)/1000; N=sum(1 for s in near if f(s*1000+500))
    print(k,'victim out of melee',round(T),'s, of them with swings at the tank',N,'s; strikes',strikes,'casts',casts,'runes ready >=4: %.2f'%(sum(r>=4 for r in runes)/max(1,len(runes))),'mean RP %.0f'%(sum(rp)/max(1,len(rp))))
