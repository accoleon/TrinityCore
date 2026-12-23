from w import *
# first gather: creatures first struck before 100 s; per set, +24
SH={241813:'Gath',241808:'Matr',241809:'Year',241814:'Tend',245855:'SPIR',245567:'Effi',241812:'HOARD'}
def info(P,a,b):
    mem=P['mem'];tk=next(g for g in mem if mj.role(mem[g])=='tank');fs={};kl={};d0=0;tt=0;oth=0;hl=0;dm=C.Counter();die=[]
    for t,g,f,y,d,x,z in P['ev']:
        if t<a: continue
        if t>b: break
        if f=='damage' and y=='done':
            u=d.get('target_guid');
            if not d.get('target_entry'): continue
            fs.setdefault(u,(t,d['target_entry'],d['target']))
            dm[d['target_entry']]+=d.get('amount',0)
            if d.get('killed'): kl[u]=t
        elif f=='damage' and y=='taken' and g in mem:
            if g==tk: tt+=(d.get('health_removed') or 0)/(d.get('max_hp') or 1)
            else: oth+=(d.get('health_removed') or 0)/(d.get('max_hp') or 1)
        elif f=='death' and y=='died': die.append((round(t),mem.get(g)))
    return fs,kl,dm,tt,oth,die
if __name__=='__main__':
  for s in('no','po','qf'):
    for P in mj.load(s+'/p',['ba','bb','bc','bd']):
        fs,kl,dm,tt,oth,die=info(P,0,130)
        G=sorted(((v[0],kl.get(u),v[1]) for u,v in fs.items()),key=lambda q:q[0])
        # first cluster: until gap with none alive
        end=max((k or 130) for t,k,e in G if t<45); t0=G[0][0]
        T=sum(dm.values())
        lead=[round(k) if k else None for t,k,e in G if t<60]
        n=[sum(1 for t,k,e in G if t<=q and (not k or k>q)) for q in range(10,130,10)]
        print(s,P['s'],'first hit',round(t0),'engaged<=30s',sum(t<30 for t,k,e in G),'<=60',sum(t<60 for t,k,e in G),'alive/10s',n,'dmg M/s %.2f'%(T/1e6/(130-t0)),'tank healths %.1f oth %.1f'%(tt,oth),'dead',die)
