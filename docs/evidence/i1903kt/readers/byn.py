import sqlite3,json,bisect,collections as C,statistics as st
r=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/tmp-kt/ref.sqlite?mode=ro',uri=True)
def by(ab):
    g=[]
    for t,js in r.execute("select t,js from ev where who=8 and side='source' and ab=? and type='damage' order by t",(ab,)):
        e=json.loads(js)
        if not g or t-g[-1][0]>.15: g.append([t,[]])
        g[-1][1].append(e)
    d=C.defaultdict(list)
    for t,L in g:
        for e in L:
            if e.get('hitType')==1: d[min(len(L),16)].append(e.get('unmitigatedAmount') or e['amount'])
    print(ab,{n:(len(v),round(st.median(v))) for n,v in sorted(d.items())})
by(447258);by(415091);by(433808)
print(json.loads(r.execute("select js from ev where who=8 and side='source' and ab=447258 and type='damage' limit 1").fetchone()[0]))
