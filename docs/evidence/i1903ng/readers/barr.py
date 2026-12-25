from split import *
def seq(o,rm,a,b):
    return ' '.join({44425:'BAR',30451:'Bla',5143:'Mis',153626:'Orb',1295924:'Pri',365350:'SURGE',321507:'TOTM',1449:'Exp'}.get(c[2],str(c[2]))+f"@{c[0]-a:.0f}" for c in o['casts'] if c[1]==rm and a<=c[0]<b)
r=refside('24460440'); rm=[x for x,s in r['members'].items() if s=='Mage-Arcane'][0]
print('REF',seq(r,rm,245,320)); print('REFstack',seq(r,rm,29,95))
for o in pickle.load(open("/tmp/ng/ours.pk","rb")):
    b={'am':(376,29),'ac':(363,34)}.get(o['label'])
    if b:
        m=[x for x,s in o['members'].items() if s=='Mage-Arcane'][0]
        print(o['label'],seq(o,m,b[0],b[0]+75)); print('  stack',seq(o,m,b[1],b[1]+66))
