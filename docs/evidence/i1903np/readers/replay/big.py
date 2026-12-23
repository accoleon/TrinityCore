import fitnew as N, fitonly as O, collections as C
p,d=N.judge('x',N.Xn,N.J,1.0,8.0)
for j,f in enumerate(N.J):
    if f['level']==24 and O.peak(f)>=12: print(f['src'],f['group'][-2:],round(f['at']),'n',O.peak(f),'beside',f['d']['beside'],'pulls',f['d']['route_pulls'],'p %.2f stored %.2f (t %.2f o %.2f)'%(p[j],f['d']['proj_death_chance'],N.Xn[j][0],8*N.Xn[j][1]),'kill %d fight %d'%(N.Xn[j][2],f['o']['fight_s']),f['deaths'][:4],dict(C.Counter(l[2] for l in f['life'].values())))
