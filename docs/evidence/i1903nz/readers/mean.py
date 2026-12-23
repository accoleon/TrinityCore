import sys
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
sys.argv=['casts.py',W+'retail.json',W+'ours.json','--detail','0']
sys.path.insert(0,'.')
exec(open('casts.py').read())
import statistics as st
for k in keys:
    if k[1] not in SP: continue
    f=lambda X:[g for h in ('done',) for g in X[1][k+(h,)] if g<45]
    a,b=f(A),f(B)
    if len(a)>5 and len(b)>5: print(NAME[k[0]],SP[k[1]],'mean gap after finish %.2f (n%d) %.2f (n%d)'%(st.mean(a),len(a),st.mean(b),len(b)))
f=[g for g in A[1][(241869,1241463,'done')]]; import collections
print(sorted(collections.Counter(round(v/1.215)*1.215 for v in f).items()))
f=[g for g in A[1][(245855,1238687,'done')]]; print(sorted(collections.Counter(round(v,1) for v in f).items()))
