import fitnew as N
for c in ((1.0,8.0),(.98,7.84),(.97,7.75),(.96,7.7),(.95,7.6),(.9,7.2)):
    p,d=N.judge('%s/%s'%c,N.Xn,N.J,*c); print(c,'expected %.1f seen %d'%(sum(p),sum(d)))
