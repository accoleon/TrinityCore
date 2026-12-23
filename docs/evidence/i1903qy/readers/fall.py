"""fall.py: per unsheltered member at a wind start: distance to its spot over the last 7 s, its casts, root rows"""
import sys,math,re,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
want=[l.split() for l in open('/tmp/qy/tombs.txt') if "'why': 'fighting'" in l or "'not_arrived'" in l]
cache={}
for w in want:
    S,k,t,m=w[0],w[1],float(w[2]),w[3]
    if (S,k) not in cache: cache.clear(); cache[(S,k)]=next(iter(mj.load(f'/tmp/qw/{S}/p',[k])))
    P=cache[(S,k)]; ev,mem=P['ev'],P['mem']
    g=[e for e in ev if e[1] and mem[e[1]].startswith(m) and t-7<=e[0]<=t+1]
    sp=[e for e in g if e[2]=='shelter' and e[3]=='target']
    tr=[(round(e[0]-t,1),e[4].get('index'),e[4].get('via'),e[4].get('path_yd') and round(e[4]['path_yd'],1),e[4].get('result')) for e in sp]
    pos=[];last=None
    for e in g:
        if e[5] is not None:
            b=int((e[0]-t)//1)
            if b!=last: pos.append((b,round(e[5]),round(e[6]))); last=b
    oth=C.Counter((e[2],e[3],e[4].get('what') or '',e[4].get('spell') or '') for e in g if e[2] in('spacing','avoid','cc','control','steer'))
    casts=[(round(e[0]-t,1),e[4].get('spell'),e[4].get('cast_ms')) for e in g if e[2]=='rotation' and e[3]=='cast']
    print(S,k,round(t),m,'spot',re.search(r"'spot_yd': ([-\d.]+)",' '.join(w)).group(1)[:4],'\n   tgt',tr,'\n   pos',pos,'\n   cast',casts[:8],'\n   ',oth.most_common(8))
