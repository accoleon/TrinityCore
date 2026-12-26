"""ticks.py DIR...: world update diff (tick.txt) from the first second, and the world updates in each minute (`world_tick` rows of perf.txt)."""
import sys,statistics as st
for d in sys.argv[1:]:
    v=sorted(int(l.split()[1]) for l in open(d+'/tick.txt') if len(l.split())>1 and l.split()[1].isdigit())
    print(d.split('/')[-1],'diff ms: samples',len(v),'median',st.median(v),'p95',v[int(.95*len(v))],'max',v[-1])
    m={}
    for l in open(d+'/perf.txt'):
        if 'BOTPERF world_tick' in l:
            f=dict(x.split('=') for x in l.split() if '=' in x);m[int(l.split()[0])]=(int(f['calls']),round(float(f['window_s'])),round(int(f['max_us'])/1000))
    a=list(m.items());print('  updates a minute',[round(c*60/w) for _,(c,w,x) in a],'longest update ms',[x for _,(c,w,x) in a])
