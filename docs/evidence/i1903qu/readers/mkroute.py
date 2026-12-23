"""route early out of route blood's lines: the +21 log's packs before The Hoardmonger in, pulls 16, 24 and 29 out"""
import re
p='/tmp/qu/g/den-of-nalorakk.guide'; s=open('/tmp/qu/den.orig').read(); L=s.split('\n')
R={}
for l in L:
    m=re.match(r'route keystone/blood (\d+) (spawn .*)',l)
    if m: R[int(m[1])]=m[2]
new=[1,('spawn 11000528 | the +21 log first hit 25 s, 7 forces: Earthwhisper Tender x1'),2,('spawn 11000545 | the +21 log first hit 36 s, 7 forces: Keen-Eyed Striker x1'),3,
 ('spawn 11000504 | the +21 log first hit 36 s; its patrol crosses the first gather, 25 forces: Spirit of Hunger x1'),4,5,
 ('spawn 11000585,11000579,11000580 | the +21 log first hit 114-115 s, on the way to the next pull, 21 forces: Keen-Eyed Striker x3'),6,7,8,9,
 10,11,12,13,14,15,17,18,19,20,21,22,23,25,26,27,28,30,31,32,33,34,35]
num={};out={}
for i,x in enumerate(new,1):
    if isinstance(x,int): num[x]=i; out[i]=R[x]
    else: out[i]=x
sp=lambda a,b:','.join(re.match(r'spawn ([\d,]+)',out[i])[1] for i in range(a,b+1))
def block(a,b): return [f'route keystone/early {i} {out[i]}' for i in range(a,b+1)]
def chain(i,a,b,why,at): return [f'pull {i} of early spawn {sp(a,b)} | route early pulls {a}-{b}{why}',f'stand chain {i} tank | {at}']
A=['# The fourth keystone route, for the same parties: route blood with the packs that the +21 Mythic+ reference fights before The Hoardmonger on the',
 "# party's way: 11000528, 11000545 and the Spirit of Hunger 11000504 in the first gather, the three Keen-Eyed Strikers before the second. Their 60 forces",
 "# take the place of route blood's pulls 16, 24 and 29 (56), which stand beside the way. The reference leaves route blood's pulls 30 and 31 instead: it",
 '# draws the Grizzled Warbringer away and ends its fight with Shadowmeld (58984), and runs past the packs 31 and 35 under one Shroud of Concealment',
 '# (114018), 136 yd in 14 s. No means of a `passage` line does either: the Warbringer cannot be held, the way leads 8 yd past it, and the way past both',
 "# packs outlasts the Shroud at a run. `seconds` stands behind blood's and wide's: the route is followed when it is named, until keys on it are compared.",
 'named_route 3 early tank 250 seconds 2021 | raider.io runs 26968381 and 22980036']
A+=chain(3010,1,8,': one gather','the tank stands by its last pack')+chain(3090,9,11,'','the tank stands by the Spirit of Hunger')+['# route early before kill 241812 (The Hoardmonger): 216 forces']+block(1,13)+[f'lust route early/{num[4]} | first gather, at its stand']
a,b=num[10],num[28]
B=chain(3140,a,num[15],'',"route blood's stand")+chain(3200,num[17],num[22],'','the snow field as one gather')+chain(3270,num[25],num[28],'','the ridge as one gather')+['# route early before kill 244100 (Sentinel of Winter): 323 forces']+block(a,b)+[f'lust route early/{num[21]} | the snow field: the reference Heroism at 685 s']
C_=chain(3310,num[30],num[31],'','both packs stand on the only way')+chain(3330,num[32],num[33],'','both packs as one gather')+['# route early before kill 246404 (Nalorakk): 195 forces; route total 734 of 729']+block(num[30],num[35])+[f'lust route early/{num[32]} | the third Heroism']
for l in L:
    m=re.match(r'passage keystone/blood (\d) before (\d+) (.*)',l)
    if m: C_.append(f'passage keystone/early {m[1]} before {num[int(m[2])]} {m[3]}')
def after(prefix,add):
    i=max(k for k,l in enumerate(L) if l.startswith(prefix)); L[i+1:i+1]=add
after('lust route wide/6 ',['']+A); after('lust route wide/23 ',['']+B); after('passage keystone/wide 2',['']+C_)
open(p,'w').write('\n'.join(L)); print(num,b)
