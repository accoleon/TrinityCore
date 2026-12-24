# server cost over a set: bots perf windows with 35+ bots, and the longest world tick. usage: cost.py label=dir ...
import re,sys,collections,statistics as st,os
for a in sys.argv[1:]:
  lab,d=a.split('='); T=collections.defaultdict(lambda:[0,0,0]); n=set()
  for i,l in enumerate(open(d+'/perf.txt')):
    m=re.search(r'BOTPERF (\w+) bots=(\d+) window_s=(\d+) calls=(\d+) .*?total_us=(\d+).*?max_us=(\d+)',l)
    if m and int(m[2])>=35: t=T[m[1]]; t[0]+=int(m[4]); t[1]+=int(m[5]); t[2]=max(t[2],int(m[6])); m[1]=='ai_update' and n.add(i)
  w=max(1,len(n))
  print(lab,'windows',w,{k:f'{T[k][1]/max(1,T[k][0]):.0f} us x {T[k][0]/w/60:.0f}/s = {T[k][1]/w/60e6*100:.2f}% core, max {T[k][2]/1000:.1f} ms' for k in('ai_update','hazard_avoid','escape_spot','place_plan') if T[k][0]})
  x=open(d+'/tick.txt').read(); print('   tick sample',x.splitlines()[len(x.splitlines())//2][:200])
