from ourrogue import *
for S in oload('tk.sqlite'):
    A=oanchors(S);r=next((round(t) for t,n in A if n=='Ridge'),None)
    d=sqlite3.connect('file:tk.sqlite?mode=ro',uri=True)
    e=[x[0] for x in d.execute("select entry from unit where name='Avatar of Determination'")]
    print(S['run'],r,'avatar last hit',max((round(x[0]) for x in S['dmg'] if x[3] in e),default=None),end=' | ')
