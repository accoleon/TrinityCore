"""The per-Effigy table of our +24 parties and its totals (reads ours.pkl)."""
import pickle,collections,math,statistics as st,bisect
O=pickle.load(open('../scratch/ours.pkl','rb'))
def md(v): v=[x for x in v if x is not None]; return round(st.median(v),1) if v else None
def pc(v,q): v=sorted(x for x in v if x is not None); return round(v[min(len(v)-1,int(len(v)*q))],1) if v else None
R=[]
for d,o in O.items():
    bots=o['bots']
    for e in o['E']:
        k=(e['run'],e['party']); ev=[t for t,*_ in e['b']]+[z[0] for z in e['dm']]+e['c']
        t0=min(ev); sc=[t for t,g in o['SC'].get(k,[]) if t<=t0+400 and t>t0-8000]; sm=max(sc) if sc else None
        ts=sm or t0; kill=[z[0] for z in e['dm'] if z[4]]; end=kill[0] if kill else max(ev)
        tot=sum(z[3] for z in e['dm']); 
        ords=[(t,b,p) for t,b,p in o['orders'].get(k,[]) if p['target_guid']==e['guid'] and p['target_entry']==245567]
        summoner=[g for t,g in o['SC'].get(k,[]) if t==sm]
        sd=[t for t,g in o['sdead'].get(k,[]) if t>=ts-500]
        R.append(dict(d=d,k=k,guid=e['guid'],ts=ts,sum_known=bool(sm),end=end,killed=bool(kill),life=(end-ts)/1000,tot=tot,b=[t for t,*_ in e['b']],c=e['c'],pos=e['b'][0][1:3] if e['b'] else None,dm=e['dm'],ords=ords,sdead=sd,dead=[t for t,g in o['dead'].get(k,[]) if ts-1000<=t<=end+1000],lost=[t for t,g in o['dead'].get(k,[]) if ts-60000<=t<=end]))
pickle.dump(R,open('../scratch/R.pkl','wb'))
if __name__=='__main__':
    for d in list(O)+['all']:
        v=[r for r in R if d in('all',r['d'])]; kl=[r for r in v if r['killed']]
        print(d,'n',len(v),'killed',len(kl),'health (killed, damage dealt)',md([r['tot'] for r in kl]),pc([r['tot'] for r in kl],.9),'life killed med',md([r['life'] for r in kl]),'p75',pc([r['life'] for r in kl],.75),'p90',pc([r['life'] for r in kl],.9),'life not killed med',md([r['life'] for r in v if not r['killed']]),'fin casts/unit',round(sum(len(r['c']) for r in v)/len(v),2),'killed only',round(sum(len(r['c']) for r in kl)/max(1,len(kl)),2),'first cast begin after summon',md([(r['b'][0]-r['ts'])/1000 for r in v if r['b'] and r['sum_known']]),'finished casts by killed/not',sum(len(r['c']) for r in kl),sum(len(r['c']) for r in v if not r['killed']))
    print('not killed: end reason'); 
    ct=collections.Counter()
    for r in R:
        if r['killed']: continue
        sd=[t for t in r['sdead'] if t<=r['end']+1500]; ct[('Spirit died before the end' if sd else 'Spirit not dead','members died in life %d'%min(5,len(r['dead'])),'life '+('<10' if r['life']<10 else '10-60' if r['life']<60 else '60-170' if r['life']<170 else '>170'))]+=1
    for a,b in ct.most_common(): print('  ',b,a)
    h=collections.Counter(); f=collections.Counter()
    for r in R:
        q=min(len(r['c']),6); h[q]+=1; f[q]+=len(r['c'])
    print('Effigies by finished casts (6 = 6+)',sorted(h.items()),'casts they make',sorted(f.items()))
