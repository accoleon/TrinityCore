"""sum.py hl-X.txt: per party the Feasts' first ticks and total, the healer's and Arms' cooldowns"""
import re,sys
for f in sys.argv[1:]:
  s=open(f).read()
  for b in s.split('\n=== ')[1:]:
    n=b.split()[0]; F=[(float(a),float(v)) for a,v in re.findall(r'Feast\s+(-?[\d.]+) total ([\d.]+)M',b)]; c=re.search(r'cds (.*)',b).group(1)
    st=[t for i,(t,_) in enumerate(F) if i==0 or t-F[i-1][0]>3]
    print(n,'| Feasts',st,round(sum(v for _,v in F),1),'M |',[x for x in c.split() if re.search('HealingTide|SpiritLink|Rallying|AstralShift|Ascend|Earth|Fortifying|Barkskin|SurvivalI|DiebytheS|HealthPotion',x)])
