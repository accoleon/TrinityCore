import json,collections as C,sys
o=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903rg/work/ref.json')); print({k:len(v) for k,v in o.items()})
def win(a,b,st=4):
    first={};last={};ent={}
    for t,w,n,k,sp,am in o['done']: first.setdefault(k,t); last[k]=t; ent[k]=n
    print('  t alive | tank raw k/s lost | others lost | party dmg')
    t=a
    while t<b:
        al=C.Counter(ent[k] for k in first if first[k]<=t+st and last[k]>t)
        tk=[x for x in o['taken'] if t<=x[0]<t+st]
        print(f"{t:5} {sum(al.values()):3} | {sum(x[4]+x[5] for x in tk if x[1]=='Blood')/st/1e3:5.0f} {sum(x[4] for x in tk if x[1]=='Blood')/st/1e3:5.0f} | {sum(x[4] for x in tk if x[1]!='Blood')/st/1e3:5.0f} | {sum(x[5] for x in o['done'] if t<=x[0]<t+st)/st/1e3:6.0f} | hp {min([x[6]/x[7] for x in tk if x[1]=='Blood' and x[6] and x[7]],default=1):.2f} "+' '.join(f'{e}x{n}' for e,n in al.most_common()))
        t+=st
    print('deaths'); d=C.defaultdict(list)
    for k in first:
        if a<=last[k]<=b and first[k]>a-60: d[ent[k]].append((round(first[k]),round(last[k])))
    for e in d: print('  ',e,sorted(d[e],key=lambda x:x[1]))
    c=C.defaultdict(list)
    for t,w,s in o['casts']:
        if a<=t<=b: c[w,s].append(round(t))
    return c
if __name__=='__main__':
    c=win(int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]))
    for k,v in sorted(c.items()):
        if len(v)<=6: print(k,v)
