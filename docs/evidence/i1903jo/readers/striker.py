"""striker.py REF PKL..: 1238439 of the Keen-Eyed Striker: applications (runs of ticks) by member, ticks and damage 0..+90 s"""
import sys; sys.path.insert(0,'rd')
from common import *
for f in sys.argv[1:]:
    D=pickle.load(open(f,'rb')); D={'ref':D} if 'done' in D else D
    for n,P in D.items():
        r=C.defaultdict(list); 
        for x in sorted(P['taken']):
            if x[2]==1238439 and -10<x[0]<90: r[x[1]].append(x[0])
        o={}
        for m,T in r.items():
            runs=[];
            for t in T:
                if runs and t-runs[-1][1]<=1.6: runs[-1][1]=t; runs[-1][2]+=1
                else: runs.append([t,t,1])
            o[m]=[(round(a),round(b-a),c) for a,b,c in runs]
        print(f[:3],n,o)
