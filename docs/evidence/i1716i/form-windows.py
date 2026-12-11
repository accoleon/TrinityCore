import re,sys,collections
name=sys.argv[1]; f=sys.argv[2]
win=None; out=[]
src=collections.Counter()
for line in open(f, errors='replace'):
    if f"Devourer: {name} " not in line: continue
    if 'enters Void Metamorphosis' in line:
        win={'souls':0,'max_counter':0,'src':collections.Counter(),'gathers':0}
    elif 'leaves Void Metamorphosis' in line and win is not None:
        m=re.search(r'after (\d+) ms',line); win['ms']=int(m.group(1)); out.append(win); win=None
    elif win is not None:
        if 'harvests a soul in the form' in line:
            win['souls']+=1
        m=re.search(r'soul fragments \+(\d+) from (.*?)( in the form)?$',line.strip())
        if m:
            k=m.group(2); k='Void Ray tick' if k.startswith('a hit of 121') else ('other hit' if k.startswith('a hit') else k)
            win['src'][k]+=int(m.group(1))
for i,w in enumerate(out):
    print(f"window {i+1}: {w['ms']/1000:.1f} s, souls harvested {w['souls']} ({w['souls']/(w['ms']/1000):.2f}/s), fragments by source {dict(w['src'])}")
