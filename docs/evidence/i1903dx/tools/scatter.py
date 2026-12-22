"""One run per line: the first own positions of an entry's units in a box (x0,x1,y0,y1), with the seconds since the fight start.
Usage: scatter.py UNITS.json ENTRY x0 x1 y0 y1"""
import sys,json
runs=json.load(open(sys.argv[1]));e=int(sys.argv[2]);x0,x1,y0,y1=map(float,sys.argv[3:7])
for r in runs:
    if not r['hits']: continue
    L=sorted((u['pos'][0],u['pos'][1],round(u['first']),u['pos_dt']) for u in r['units'].values() if u['id']==e and u['pos'] and x0<=u['pos'][0]<=x1 and y0<=u['pos'][1]<=y1 and u['pos_dt']<=1.5)
    if L: print(' +%d'%r['key'],' '.join('(%.1f,%.1f)@%d'%(a,b,c) for a,b,c,d in L))
