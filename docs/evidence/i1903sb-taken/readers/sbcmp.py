"""sbcmp.py: the wave beside the log: damage taken, health lost and healing by role to the end of the gather and to second 115; the band asked is 0.75 to 1.33."""
import pickle,statistics as S,sys
X=pickle.load(open('ext_sb.pkl','rb')); L=next(x for x in pickle.load(open('ext_old.pkl','rb')) if x['name']=='24460440'); O=[x for x in X if x['side']=='ours']
wiped=lambda x:any(t<=x['end'] for t,_ in x['dead'])
def tk(x,role,b,c): return sum((r[4]+r[5] if c else r[4]) for r in x['taken'] if r[0]<b and (role=='all' or r[1]==role or role=='dealers' and r[1] not in('Tank','Healer')))/1e6
for c,n in((1,'taken with absorbs'),(0,'health lost')):
    for role in('Tank','Healer','dealers','all'):
        a=[tk(x,role,999,c)/tk(L,role,999,c) for x in O if not wiped(x)]; b=[tk(x,role,100,c)/tk(L,role,100,c) for x in O]
        print(f'{n:20}{role:8} log to its end {tk(L,role,999,c):6.1f} M | whole gather, clean keys: median x{S.median(a):.2f} ({min(a):.2f}-{max(a):.2f}), outside 0.75-1.33: {sum(not .75<=v<=1.33 for v in a)} of {len(a)} | to 100 s all keys: x{S.median(b):.2f} ({min(b):.2f}-{max(b):.2f})')
