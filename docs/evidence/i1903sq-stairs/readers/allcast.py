"""allcast.py PKL FROM TO: every cast of all members, ours by row type cast/move ability."""
import pickle,sys,collections as C
d=pickle.load(open(sys.argv[1],'rb')); a=d['a']; lo,hi=float(sys.argv[2])+a,float(sys.argv[3])+a
for t,m,f,y,p in d['rows']:
    if lo<=t<=hi and ('move_ability' in y or y in('burst_window','deaths_advance') or 'speed' in str(p)[:400] and f not in('metrics','rotation')): print(round(t-a,1),m,f,y,str(p)[:260])
