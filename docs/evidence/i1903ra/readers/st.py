import pickle,math
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
for s,k,t,ws in [('qr','bb',490,['Bloo']),('qr','bb',497,['Subt','Elem']),('qr','bd',1924,['Arms']),('qf','bb',869,['Holy','Bloo']),('qf','bb',1776,['Arms']),('qf','bc',1940,['Arms']),('qf','bd',359,['Elem']),('qf','bb',265,['Subt'])]:
    P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
    for w in ws:
        g=next(a for a,b in P['mem'].items() if b[:4]==w)
        E=[e for e in P['ev'] if e[1]==g]
        r=[e for e in E if e[3]=='ride' and abs(e[0]-t)<1.5 and e[4]['result']=='struck'][0]; T=r[0]
        rev=[e[0] for e in E if e[2]=='death' and e[3]=='revived' and e[0]<T]
        d=[(round(e[0]-T,1),e[2]+'.'+e[3],e[4].get('spell'),e[4].get('source_entry') or e[4].get('target_entry'),e[4].get('periodic')) for e in E if T-3<e[0]<T+3 and e[2]in('damage','combat') and e[3] in('taken','done','enter','leave','state')]
        comb=[(round(e[0]-T,1),e[2]+'.'+e[3],str(e[4])[:200]) for e in E if T-4<e[0]<T+1 and ('combat' in e[2] or 'combat' in e[3])]
        nr=[(round(e[0]-T,1),e[4]['case'],e[4]['result'],round(e[4]['rode_yd'])) for e in E if e[3]=='ride' and T<e[0]<T+150]
        others=[(P['mem'][x[1]][:4],round(x[0]-T,1)) for x in P['ev'] if x[2]=='damage' and x[3]=='taken' and x[1] and x[1]!=g and abs(x[0]-T)<2 and (x[4].get('source_entry')or 0)>200000][:3]
        print(s,k,w,round(T),'rode',round(r[4]['rode_yd']),'revived',[round(T-x) for x in rev[-1:]],'dmg',d[:8],'comb',comb[:4],'next',nr[:3],'others',others)
