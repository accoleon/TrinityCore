"""The members' deaths of the archives with Rallying Cry standing (10 s after a cast of 97462, read from the unpacked archive /tmp/i1903es/SET.sqlite)."""
import pickle,sys,sqlite3,collections
DIR='/tmp/i1903fm'; CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
for s in sys.argv[1:] or ('dd','df','dg','dn','dj'):
    d=pickle.load(open(f'{DIR}/h_{s}.pkl','rb')); b=d['bots']
    rc=collections.defaultdict(list); n=collections.Counter()
    c=sqlite3.connect(f'file:/tmp/i1903es/{s}.sqlite?mode=ro',uri=True)
    for r,t in c.execute("select run_id,t from event where type='cast' and subsystem='Combat' and json_extract(payload,'$.spell')=97462"): rc[r].append(t); n['casts of Rallying Cry']+=1
    saved=0
    for h in d['H']:
        if not h[11]: continue
        ro=CLS.get(b[h[2]][1]); up=any(0<=h[1]-t<10000 for t in rc[h[0]])
        n[ro+' killed by a hit']+=1
        if up:
            n[ro+' killed with it standing']+=1; mx=h[10]
            # 5 points more maximum and current health: the hit kills when what it took beyond the health is more than that
            if h[15] and h[8]-h[13]-h[15]<.05*mx/1.12: n[ro+' would outlive that hit']+=1
    print(s,dict(n))
