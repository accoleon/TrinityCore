import pickle,statistics as st,collections as C
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
R={'K':'tank','B':'healer','G':'dealer','T':'dealer'}
rows=[]
for x in P:
    nm={g:a for g,a,_ in x['pl']}
    tk=C.defaultdict(list)
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken': tk[g].append((t,d))
    strikes=[(t,g,d) for g in tk for t,d in tk[g] if d['spell'] in(1235125,1234681) and d['kind']!='periodic' and t<=x['e']]
    pr=[(t,d) for t,g,f,ty,d,_,_ in x['ev'] if f=='heal' and ty=='projection']
    for ts,g,h in strikes:
        for t,d in pr:
            if d['member_guid']==g and ts-2500<t<ts-20:
                w=[e for tt,e in tk[g] if t<tt<=t+2500]
                dead=any(e['killed'] for e in w)
                mx=h['max_hp']
                raw=sum(e['health_removed']+e['absorbed']+e.get('overkill',0) for e in w)*100/mx; rem=sum(e['health_removed']+e.get('overkill',0) for e in w)*100/mx
                strike=100*(h['health_removed']+h['absorbed']+h.get('overkill',0))/mx; after=100*h['hp']/mx
                rows.append(dict(role=R[nm[g][0]],who=nm[g][:5],t=(t-ts)/1000,now=d['now_pct'],proj=d['projected_pct'],cast=d['cast_pct'],per=d['periodic_pct'],raw=raw,rem=rem,strike=strike,after=after,scale=d['hits_scale'],due=d['due_pct'],share=d['health_share_other'],end=min(100,d['now_pct']+0)-rem, spell=h['spell']))
def med(v): return f"{st.median(v):.0f}" if v else '-'
for r in ('tank','healer','dealer','Gelve','Gougl','Tetho'):
    v=[a for a in rows if a['role']==r or a['who']==r]
    print(r,len(v),'cast',med([a['cast'] for a in v]),'strike',med([a['strike'] for a in v]),'raw in window',med([a['raw'] for a in v]),'cast+per',med([a['cast']+a['per'] for a in v]),'| err raw med',med([a['cast']+a['per']-a['raw'] for a in v]),'abs',med([abs(a['cast']+a['per']-a['raw']) for a in v]),'| due',med([a['due'] for a in v]),'rem',med([a['rem'] for a in v]),'err',med([a['due']-a['rem'] for a in v]),'abs',med([abs(a['due']-a['rem']) for a in v]),'| unscaled share',med([(a['cast']+a['per'])*a['share']-a['rem'] for a in v]),'abs',med([abs((a['cast']+a['per'])*a['share']-a['rem']) for a in v]),'| noscale noshare abs',med([abs(a['cast']+a['per']-a['rem']) for a in v]),'| scale',med([a['scale'] for a in v]),'IQR',[round(q,2) for q in st.quantiles([a['scale'] for a in v],n=10)],'| proj',med([a['proj'] for a in v]),'end',med([max(0,a['end']) for a in v]),'after',med([a['after'] for a in v]))
v=[a for a in rows if a['role']=='dealer']
for a in v[::6]: print({k:(round(z,2) if isinstance(z,float) else z) for k,z in a.items()})
