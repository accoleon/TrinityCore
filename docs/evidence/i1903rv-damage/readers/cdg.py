from mix import *; import statistics as S
K=(462241,462242,462243,462244,462247,462248)
def q(rows): # non crit
    e=[x[1] for x in rows if x[2]==196819 and not x[3] and x[1]]; m=S.median(e)
    print('  eviscerate non-crit median %.0f n %d'%(m,len(e)),{k:(len(v),round(S.median(v)/m,2)) for k in K for v in [[x[1] for x in rows if x[2]==k and not x[3] and x[1]]] if v})
for route in ('blood','log-24953478','log-23320902','log-24460440'): print(route); q([(e[0],e[2],e[4],e[6]) for e in refev(route)])
for p,route in ((J+'rh.sqlite','blood'),('/tmp/rv/rm.sqlite','log-24953478')):
    rows=[]
    for P in ours(p,route): rows+=[(t,a,s,bool(f&2)) for t,s,a,f in P.d.execute('select t,spell,amount,flags from damage_done where run_id=? and instance_id=? and spell in (196819,462241,462242,462243,462244,462247,462248)',(P.run,P.inst))]
    print('ours',route); q(rows)
