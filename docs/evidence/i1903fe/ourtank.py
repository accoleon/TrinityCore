"""How long our Brewmaster lives under a load at least as large as the reference's Sentinel + pack: per tank life-window of W seconds, damage landed before absorbs (damage + absorbed, Stagger's ticks left out) per second, the sum the log's amount + absorbed gives, the lowest health and whether the tank died in the window or the 5 s after it. Usage: ourtank.py DB..."""
import sys,sqlite3,json,collections,bisect
W=80
B=[(0,.2),(.2,.35),(.35,.5),(.5,.65),(.65,.8),(.8,1.0),(1.0,9)]
for db in sys.argv[1:]:
    q=sqlite3.connect('file:%s?mode=ro'%db,uri=True); tanks=[g for g,in q.execute('select guid from bot where class=10')]
    n=collections.Counter(); d=collections.Counter(); low=collections.defaultdict(list); top=[]
    for g in tanks:
        ev=[]; 
        for t,p,run in q.execute("select t,payload,run_id from event where guid=? and subsystem='Combat' and type='taken' and map=2825 order by t",(g,)):
            x=json.loads(p)
            ev.append((t/1000,0 if x['spell']==124255 else x['original']*x.get('damage_mult',1),x['hp']/max(1,x['max_hp']),x['killed'],x['damage']+x['absorbed'] if x['spell']!=124255 else 0,x['source']))
        dead=[t/1000 for t,in q.execute("select t from event where guid=? and subsystem='Combat' and feature='death' and type='died' and map=2825",(g,))]
        i=0
        while i<len(ev):
            s=ev[i][0]; j=i
            while j<len(ev) and ev[j][0]<s+W: j+=1
            w=ev[i:j]; died=[t for t in dead if s<=t<=s+W+5]; span=W if not died else max(5,died[0]-s)
            # only windows of steady fighting
            if len({int(e[0]-s)//10 for e in w})>=(7 if not died else 1):
                r=sum(e[4] for e in w if not died or e[0]<=died[0])/span/1e6; b=next(k for k,(a,c) in enumerate(B) if a<=r<c)
                n[b]+=1; d[b]+=bool(died); low[b].append(min(e[2] for e in w)); top.append((r,bool(died),min(e[2] for e in w),sum(e[4] for e in w)/span/1e6,collections.Counter(e[5] for e in w).most_common(2)))
            i=j
    print(db,'tanks',len(tanks))
    for k,(a,c) in enumerate(B):
        if n[k]: l=sorted(low[k]); print('  %.1f-%.1f M/s landed: %d windows, %d with the tank dead, lowest health median %.0f%%'%(a,c,n[k],d[k],100*l[len(l)//2]))
    for x in sorted(top,key=lambda x:-x[0])[:14]: print('    %.2f M/s, died %s, lowest %.0f%%, %s'%(x[0],x[1],100*x[2],x[4]))
