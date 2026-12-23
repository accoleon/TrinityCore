"""whole.py: every refused larger gather of the recorded keys: the chance of the whole and of its packs on their own, with the party's model; which a rule on what the whole adds takes"""
from plib import *
L=lib(); H=lambda x:-math.log1p(-min(x,.9999))
def ents(num):
    for r in ('blood','wide'):
        v=ROUTE.get(r,{}).get(num)
        if v:
            e=[ENT.get(sp) for sp in v]
            if all(e): return e
    return None
rows=[]
for k in sorted(F['DEC']):
    for t,d in F['DEC'][k]:
        if 'chance_' not in d['refused']: continue
        first=[x for x in d['refused'].split() if 'chance_' in x][0]; num,es,why=first.split(':')[:3]
        if not d['route_pulls']: continue
        taken=C.defaultdict(list); ok=True
        for u in d['route_pulls'].split(','):
            n=int(u.split('.')[0])
            if n not in taken:
                e=ents(n)
                if not e: ok=False; break
                taken[n]=e
        if not ok: continue
        new=[int(x) for x in es.split(',')]; n0=int(num.split('.')[0])
        if n0 in taken:
            for e in new:
                if e in taken[n0]: taken[n0].remove(e)
        packs=[p for p in taken.values() if p]+[new]
        lim=d['max_death_chance']; rec=re.findall(r'(\d+)p?:([\d.]+|inf)/[^/]*/(\d+)%\w*([+-])',d['candidates']); bad=[int(r[2])/100 for r in rec if r[3]=='-']; bad=bad[1:] if d['reason']=='forced' else bad; whole=bad[0] if bad else None
        al=[project(L,k,d,[T(F['LV'][k],e) for e in p],2.) for p in packs]
        ap=sum(H(a['x']) for a in al); wa=max(a['x'] for a in al)
        rows.append((F['LV'][k],k,round(t),d['route_pulls'],num,d['beside'],lim,whole,d['proj_death_chance'],ap,wa,sum(len(p) for p in packs),[round(a['x'],2) for a in al],d['reason']))
if __name__=='__main__':
    for lv in(24,20):
        for r in rows:
            if r[0]!=lv or r[7] is None: continue
            add=1-math.exp(-max(0,H(r[7])-r[9])); 
            f=r[10]>r[6] and add<=.05; g=add<=.05 and r[7]<=.35*r[6]/(.25 if not r[5] else .2)
            if (f or g): print(*r[1:4],'+',r[4],'beside',r[5],'lim %.2f whole %.2f taken %.2f | apart %.2f worst alone %.2f added %.2f'%(r[6],r[7],r[8],1-math.exp(-r[9]),r[10],add),r[11],r[12],'FORCED' if f else '','WHOLE' if g else '')
        n=[r for r in rows if r[0]==lv and r[7] is not None]; print(lv,'refused',len(n),'at rest',sum(not r[5] for r in n))
