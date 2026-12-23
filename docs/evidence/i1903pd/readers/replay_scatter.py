import sys, choose as K, replay as R
SUB=[("double const scatter = other * (target.Boss ? BOSS_SCATTER : target.Scatter);","double const scatter = other * (target.Boss ? BOSS_SCATTER : target.Entry == 250478 ? SQUALL : 1.0);"),("    inline double CUT_SEC = 1e9;","    inline double CUT_SEC = 1e9;\n    inline double SQUALL = %s;")]
F=R.load('no','nb','mj'); R.health(F); old=R.SEED[250478]; best={}
for f in F:
    if f['src']!='no' or f['o'].get('free') or f['spec']!='Blood': continue
    k=f['level'],f['group'][-1]
    if 1000<=f['at'] and k not in best: best[k]=f
libs={s:R.lib('t%s'%s,None,((SUB[0]),(SUB[1][0],SUB[1][1]%s))) for s in ('1.0','0.35')}
print('row, scatter | packs 25-28 per party | pack 28 alone')
for row in (235e3,341e3,480e3,530e3):
    for s,L in libs.items():
        R.SEED[250478]=(40e3 if row!=235e3 else old[0],row,old[2]); o=[]
        for ns in ((25,26,27,28),(26,27,28),(27,28),(28,)):
            o.append(' '.join('%.2f'%K.chance(L,f,[(f'{n}.{i}',p) for n in ns for i,p in enumerate(K.packs('keystone/blood',n))],[])[0] for k,f in sorted(best.items())))
        print(int(row),s,'|',' | '.join(o))

