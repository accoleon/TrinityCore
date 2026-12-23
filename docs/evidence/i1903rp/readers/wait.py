"""our draws: from the row that drew a pack to the next leg's row: how long, and whether the walk on leads to the creatures"""
import pickle,math
from norm import at
G=[g for g in pickle.load(open('gathers.pkl','rb')) if g['side']=='ours' and g['stand'] and g['stand']-g['contact']>=5]
n=0;tot=0;ah=0;aht=0;beh=0;stop=0; L=[]
for g in G:
    R=[(t,d) for t,d in g['rows'] if d.get('result') in('draw','target','stand','regroup')]
    for i,(t,d) in enumerate(R):
        if d['result']!='draw' or d.get('cast_result') or not g['contact']-1<=t<g['stand']: continue
        nx=next(((tt,dd) for tt,dd in R[i+1:] if dd['result']!='draw'),None)
        if not nx or nx[1]['result']!='target': continue
        w=nx[0]-t; a=at(g['track'],nx[0]); b=at(g['track'],nx[0]+2)
        sp=[s for tt,s in g['sp'] if t<=tt<=nx[0]+.3]
        if not a or not b or not sp: continue
        last=sp[-1]; far=[u.split(':') for u in last['units'].split(';')]
        cr=[(float(u[1])-a[0],float(u[2])-a[1]) for u in far]; v=(b[0]-a[0],b[1]-a[1]); vl=math.hypot(*v)
        if vl<4: continue
        out=[c for c in cr if math.hypot(*c)>8]
        f=[c for c in out if (c[0]*v[0]+c[1]*v[1])/vl/max(1,math.hypot(*c))>0.5]
        pos=[at(g['track'],t+x*.25) for x in range(int(w*4)+1)]; st=sum(.25 for p,q in zip(pos,pos[1:]) if p and q and math.dist(p,q)<.75)
        n+=1;tot+=w;stop+=st; L.append((round(w,1),round(st,1),len(out),len(f),last['fighting'],d['distance']))
print(n,'packs drawn from range with another to come;',f'mean wait {tot/n:.2f} s, of it stopped {stop/n:.2f} s'); L.sort(reverse=True)
print(L)
