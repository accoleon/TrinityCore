import sys,statistics as st,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
D=C.defaultdict(list)
for S in('qr','qf'):
  for P in mj.load(f'/tmp/qw/{S}/p'):
    for e in P['ev']:
        x=e[4]
        if e[2]=='damage' and e[3]=='taken' and e[1] in P['mem'] and x.get('spell') in(1240280,1240281,1252825,1240282,1253043,1252826):
            D[P['lv'],x['spell'],P['mem'][e[1]]].append((x.get('damage',0)+x.get('absorbed',0),x.get('health_before') or x.get('max_health') or 0,x.get('original')))
        
for k,v in sorted(D.items()): print(k,len(v),'median',round(st.median(a for a,_,_ in v)/1e3),'k max',round(max(a for a,_,_ in v)/1e3),'orig med',st.median((c or 0) for _,_,c in v))
P=next(mj.load('/tmp/qw/qr/p',['bc']))
e=next(e for e in P['ev'] if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1252825); print(e)
hp=C.Counter()
for e in P['ev']:
    if e[2]=='metrics' : print(e); break
