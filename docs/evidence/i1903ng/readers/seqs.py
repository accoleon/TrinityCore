from split import *
exec(open('barr.py').read().split("r=refside")[0].split("from split import *")[1]); 
NN={188196:'LB',188443:'CL',452201:'TEMP',17364:'SS',115356:'WS',187874:'CRASH',60103:'LL',114051:'ASC',384352:'DW',470057:'VB',197214:'SUN',470411:'FS',2825:'BL'}
def sq(o,rm,a,b): return ' '.join(NN[c[2]]+f"@{c[0]-a:.0f}" for c in o['casts'] if c[1]==rm and a<=c[0]<b and c[2] in NN)
for o in pickle.load(open("/tmp/ng/new.pk","rb")):
    if o['label'] in('aa','ag'):
        m=next(x for x,s in o['members'].items() if s=='Shaman-Enhancement'); a=stack0(o['hits']); print(o['label'],a,sq(o,m,a-15,a+60))
    if o['label'] in('ab','ah','ac'):
        m=next(x for x,s in o['members'].items() if s=='Mage-Arcane'); a=stack0(o['hits']); print(o['label'],a,seq(o,m,a-8,a+60))
        print('   targets/s',[len({h[5] for h in o['hits'] if h[1]==m and t<=h[0]<t+5}) for t in range(a,a+60,5)])
