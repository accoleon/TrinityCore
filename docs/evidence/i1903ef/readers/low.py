"""Gathers of 12 or more: the member's state, the damage in the 5 s before the first tick by spell and the healer's casts, by gather size."""
import pickle,collections,cursesim as C
S=C.S; O={(x['set'],x['run'],x['g'],x['t0']):x['sz'] for x in pickle.load(open('o3.pkl','rb'))}
for z in S: z['sz']=O.get((z['set'],z['run'],z['g'],z['t0']))
B=[z for z in S if z['sz'] and z['sz']>=12]; A=[z for z in S if z['sz'] and z['sz']<12]
for lab,L in(('12+',B),('under 12',A)):
    n=len(L); print(lab,n,'dead',sum(z['dead'] for z in L),'left',sum(1 for z in L if z['logged'] and not z['saved']),'Feasts',len({(z['set'],z['run'],z['party'],z['t0']) for z in L}),'parties',len({(z['set'],z['run'],z['party']) for z in L}))
    h=[z['h1']/z['m1'] for z in L if z['h1'] and z['m1']]; print('  health at the tick, share of current maximum: under 85%',round(sum(x<.85 for x in h)/len(h),3),'cursed',round(sum((C.stacks(z['m1']) or (0,))[0]>0 for z in L)/n,3),'no Vigor',round(sum(1 for z in L if (C.stacks(z['m1']) or (0,True))[1]==False)/n,3))
    k=collections.Counter(); w=collections.Counter()
    for z in L:
        for s,e,a in z['pre']: k[(s,e)]+=a/1.1e6/n
    print('  health lost in the 5 s before, share of maximum',round(sum(k.values()),3),[(a,round(b,3)) for a,b in k.most_common(6)])
    e=collections.Counter()
    for z in L:
        e[z['orem']>.15]+=1
        if z['orem']>.15: e['dead with']+=z['dead']
        else: e['dead without']+=z['dead']
    print('  other damage in the window over 0.15',dict(e))
print('12+ by set',collections.Counter((z['set'],z['run'],z['party'],z['sz'],z['t0'],bool(0)) for z in B).most_common(30))
x=collections.Counter()
import sqlite3
o3={(x['set'],x['run'],x['g'],x['t0']):x for x in pickle.load(open('o3.pkl','rb'))}
for z in B: x.update(o3[(z['set'],z['run'],z['g'],z['t0'])]['src'])
print('12+ other damage in the window by (creature, spell), mean',[(a,round(b/len(B),3)) for a,b in x.most_common(8)])
for z in B:
    if z['dead']: print(z['set'],z['party'],z['cls'][:3],z['sz'],'stacks/AV',C.stacks(z['m1']),'h1',z['h1'] and round(z['h1'],2),'orem',round(z['orem'],2),'pre',round(sum(p[2] for p in z['pre'])/1.1e6,2),'kill',z['kill'],'left',z['logged'] and not z['saved'])
