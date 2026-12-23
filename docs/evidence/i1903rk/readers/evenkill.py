"""evenkill.py SIDES.pkl: route pulls 30+31 and 32+33 by creatures alive (seconds, damage a second), the share of each dealer's damage the two Warbringers 245146 and the others take while 4+ live, against their share of the health."""
import sys; sys.path.insert(0,'/tmp/rk'); import slib, collections as C
S=slib.load(sys.argv[1]); PACK=(245146,245143,245145,245190,245139)
for name,win in (('30+31',(30,135)),('32+33',(105,215))):
    print('== route pulls',name)
    for k in ('22980036','26968381','qzaa','qzab','qzac','qzad'):
        s=S[k]; o={b[0]:b for b in s.s['boss']}[244100][2]; lo,hi=win
        if k=='22980036':
            if name=='30+31': continue
            lo,hi=60,140
        n=C.Counter(); d=C.Counter(); four=set()
        for i in range(lo,hi):
            a={g for g in s.alive.get(int(o+i),()) if s.ent[g] in PACK}
            if a: b='1-2' if len(a)<3 else '3-4' if len(a)<5 else '5+'; n[b]+=1; d[b]+=sum(s.dmg[q].get(int(o+i),0) for q in s.dmg)
            if len(a)>3: four.add(int(o+i))
        t=C.defaultdict(C.Counter); full=C.Counter(); hits=C.defaultdict(C.Counter)
        for x in s.s['d']:
            if o+lo<=x[0]<o+hi and x[6] in PACK:
                full[x[6]]+=x[3]
                if int(x[0]) in four: t[x[1]][x[6]]+=x[3]
        tot=sum(full.values())
        print('%-9s'%k,' '.join('%s alive %2ds %.1fM/s'%(b,n[b],d[b]/n[b]/1e6) for b in ('5+','3-4','1-2') if n[b]),'| 245146: %.0f%% of the health;'%(100*full[245146]/tot),
            'of the damage with 4+ alive:',' '.join('%s %.0f%%'%(q[:4],100*t[q][245146]/max(1,sum(t[q].values()))) for q in ('Blood','Arms','Elemental','Subtlety')))
