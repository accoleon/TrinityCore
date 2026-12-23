import pickle,statistics as S
A=pickle.load(open('replay.pkl','rb')); B=[0,.05,.1,.15,.2,.26,2]
for lv in(20,24):
    for nm,g in(('recorded',lambda a:a[0]['chance']),('with the raise ending',lambda a:a[1]['new'])):
        print(f'+{lv} {nm}: band  fights  mean chance  with a death  of them with 3 or more dead')
        q=[a for a in A if a[0]['lv']==lv]
        for lo,hi in zip(B,B[1:]):
            z=[a for a in q if lo<=g(a)<hi]
            if z: print('  %.2f-%.2f %3d  %.3f  %.3f (%d)  %d'%(lo,min(hi,1),len(z),S.mean(g(a) for a in z),sum(bool(a[0]['died']) for a in z)/len(z),sum(bool(a[0]['died']) for a in z),sum(len(a[0]['died'])>2 for a in z)))
        print('   sum expected %.1f seen %d'%(sum(g(a) for a in q),sum(bool(a[0]['died']) for a in q)))
        # ranking: the chance that a fight with a death had the higher projection
        for nm2,ev in(('a death',lambda a:bool(a[0]['died'])),('3 or more dead',lambda a:len(a[0]['died'])>2)):
            p=[g(a) for a in q if ev(a)]; n=[g(a) for a in q if not ev(a)]
            if p: print('   ranked above a fight without (%s): %.2f'%(nm2,sum((x>y)+.5*(x==y) for x in p for y in n)/len(p)/len(n)))
print('crossing the limit:')
for a in A:
    r=a[0]
    if r['chance']<=r['d']['max_death_chance']<a[1]['new']: print(r['s']+r['k'],r['lv'],round(r['t']),r['d']['route_pulls'],'beside',r['beside'],'%.2f -> %.2f limit %.2f'%(r['chance'],a[1]['new'],r['d']['max_death_chance']),'raise',a[2] and '%.2f/%.2f %.0fs'%(a[2][0]/1e6,a[2][1]/1e6,a[2][2]),'died',[(round(t-r['t']),m) for t,m in r['died']][:5])
