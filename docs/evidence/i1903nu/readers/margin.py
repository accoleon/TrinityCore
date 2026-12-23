# What each planned answer would have taken off the Hearty Bellow (and off the throws) on the member that died, against the overkill of the killing hit.
import pickle
P=[x for x in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nu/hoard.pkl','rb')) if x['suf'][0]=='b']
BEL={1235125,1234681}; n=0
print('no party t member | raw % of max health since the last strike: bellow, throws, rest | healed | overkill % | less by 20/30/40 % of the bellow -> survives the killing hit')
for x in P:
    nm={g:a for g,a,_ in x['pl']}
    tk={}
    for t,g,f,ty,d,_,_ in x['ev']:
        if f=='damage' and ty=='taken' and g in nm: tk.setdefault(g,[]).append((t,d))
    kills=sorted((t,g,d) for g,v in tk.items() for t,d in v if d['killed'] and x['o']<=t<=x['e']+500)
    for t,g,d in kills:
        n+=1; mx=d['max_hp']; st=max([s for s,e in tk[g] if e['spell'] in BEL and e['kind']!='periodic' and s<=t] or [t-12000])
        if t-st>12000: st=t-12000
        w=[e for s,e in tk[g] if st<=s<=t]; raw=lambda q:100*sum(e['health_removed']+e['absorbed']+e.get('overkill',0) for e in w if q(e))/mx
        b=raw(lambda e:e['spell'] in BEL); th=raw(lambda e:e['spell']==1234846 or e['spell'] in(1234734,1235405)); al=raw(lambda e:True); ok=100*d.get('overkill',0)/mx
        print(f"{n:2} {x['suf']}{x['id']:<3}{(t-x['o'])/1000:6.1f} {nm[g][:6]} | bellow {b:4.0f} throws {th:4.0f} rest {al-b-th:4.0f} | killed by {d['spell']} overkill {ok:4.0f} | "+' '.join(f"{int(s*100)}%:{'yes' if b*s>ok else 'no'}" for s in(.2,.3,.4,1)))
