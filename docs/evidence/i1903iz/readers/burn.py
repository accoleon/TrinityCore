"""burn.py FILES: after each bellow 2+: every member but the Tank by whether a defensive or raid cooldown stood: health just after the hit, healing it got a second in the 7 s after (share of its maximum), lowest health, death. What a counted mean heal misses."""
import pickle,sys,collections as C,statistics as st
med=lambda v:st.median(v) if v else float('nan')
R=[]
for f in sys.argv[1:]:
    for p in pickle.load(open(f,'rb')):
        for b in p['bel'][1:]:
            for s in p['M']:
                if s=='Tank': continue
                tk=[e for e in p['taken'] if e[1]==s and b-.1<=e[0]<b+8]
                if not tk or tk[0][2] not in(1234681,1235125): continue
                h0=tk[0][6];loss=sum(e[4] for e in tk[1:]);end=[h for x,h in p['hp'][s] if b+6<x<b+8.2];died=any(m==s and b-.2<=x<b+9 for x,m in p['died'])
                if h0<=0: continue
                heal=((end[-1] if end else 0)-h0+loss)/8 if end else None
                sp=any(e[2]==1234846 for e in tk);bk=any(m==s and k in('Barkskin','SurvInst','Astral','DbtS') and b-8<x<b+3 for x,m,k in p['own']);raid=any(b-6<x<b+4 for x,_,r in p['raid'])
                R.append((s,round((b-9)/40.1)+1,h0,loss,heal,min(e[6] for e in tk),died,sp,bk,raid))
for s in('Healer','Feral','Arms','Outlaw'):
    for lab,F in(('clean, no defensive',lambda r:not r[7] and not r[8]),('clean, defensive',lambda r:not r[7] and r[8]),('spores, no defensive',lambda r:r[7] and not r[8]),('spores, defensive',lambda r:r[7] and r[8])):
        v=[r for r in R if r[0]==s and F(r)]
        if v: 
            hl=sorted(r[4] for r in v if r[4] is not None);print(f"{s:7} {lab:22} n {len(v):3} after the hit {med([r[2] for r in v]):.2f} loses {med([r[3] for r in v]):.2f} healed a second med {med(hl):.3f} p10 {hl[len(hl)//10] if hl else 0:.3f} lowest {med([r[5] for r in v]):.2f} dead {sum(r[6] for r in v)}")
