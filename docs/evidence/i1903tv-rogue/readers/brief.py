import re,sys
A={'Shuriken Storm':'Storm','Black Powder':'BP','Secret Technique':'ST','Shadow Dance':'DANCE','Shadow Blades':'BLADES',"Goremaw's Bite":'GB','Eviscerate':'Evi','Coup de Grace':'CdG','Shadowstrike':'SStr',"Voracious Heart of Ula'tek":'trk',"Light's Potential":'POT','Shuriken Toss':'Toss','Backstab':'Bs','Shadowstep':'STEP'}
W=re.split(r'\n(?=## )',open(sys.argv[1]).read());hi=float(sys.argv[3]) if len(sys.argv)>3 else 14
for w in W:
    h=w.split('\n')[0]
    if not re.search(sys.argv[2],h): continue
    print(h);pre=[];post=[]
    for l in w.split('\n')[1:]:
        if l.startswith('  ') and re.match(r' +(window|step)',l): print('   ',l.strip());continue
        if not l.strip(): continue
        t=float(l[:6]);n=l[7:29].strip();en=re.search(r' en +(\S+)',l).group(1);hit=re.search(r'hit (\d+)',l).group(1);tk=re.search(r'tank (\S+)',l).group(1);s=re.search(r' st(\S+)',l)
        if t<hi:(pre if t<0 else post).append(f"{A.get(n,n)}@{t:g}({en},{hit},{tk},s{s.group(1) if s else ''}){'*' if 'AncientReady' in l else ''}")
    print('  pre ',' '.join(pre));print('  post',' '.join(post))
