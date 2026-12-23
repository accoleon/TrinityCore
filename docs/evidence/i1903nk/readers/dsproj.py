"""dsproj.py: the recorded Death Strikes of the +24 keys (docs/evidence/i1903nb) recomputed: heal = the larger of the recorded minimum and rate x count, the rate read from the strikes whose heal is well over
the minimum (heal / lost); count = lost (before) and lost + absorbed less the own Blood Shield 77535 (after)."""
import pickle,os,statistics as st
for d in('nb','mj'):
  for f in sorted(os.listdir(d+'/p')):
    if f[0]!='b': continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); g=next((k for k,v in P['mem'].items() if v=='Blood'),None)
    if g is None: continue
    T=[];R=[]
    for e in P['ev']:
        if e[1]!=g: continue
        if e[2:4]==('damage','taken'):
            q=e[4]; a=q.get('absorbs'); s=dict((int(x.split(':')[0]),int(x.split(':')[1])) for x in a.split(',')) if a else {}; T.append((e[0],q['damage'],q['absorbed'],s.get(77535,0),bool(a)))
        if e[2:4]==('heal','done') and e[4]['spell']==45470:
            w=[y for y in T[-400:] if e[0]-5<=y[0]<=e[0]]; h=(e[4]['amount'])/(2 if e[4].get('crit') else 1); R.append((h,sum(y[1] for y in w),sum(y[1]+y[2]-y[3] for y in w)))
    low=st.quantiles([x[0] for x in R],n=20)[0]; up=[x[0]/x[1] for x in R if x[0]>1.6*low and x[1]>0]
    if len(up)<8: print(d,f[:2],'too few strikes over the minimum',len(up),len(R)); continue
    r=st.median(up); m=lambda i:st.mean(max(low,r*x[i]) for x in R); tot=sum(y[1]+y[2] for y in T)
    print(d,f[:2],'+%d'%P['lv'],'strikes',len(R),'minimum %.0fk rate %.2f over the minimum %d'%(low/1e3,r,len(up)),'| recorded mean %.0fk, model before %.0fk, after %.0fk (x%.2f)'%(st.mean(x[0] for x in R)/1e3,m(1)/1e3,m(2)/1e3,m(2)/m(1)),'| own shield share of absorbs %.2f, rows with absorbs named %.2f'%(sum(y[3] for y in T)/max(1,sum(y[2] for y in T)),sum(y[4] for y in T)/len(T)))
