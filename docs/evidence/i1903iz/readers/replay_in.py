"""replay_in.py OUT.txt PULLS.pkl...: the first pulls of i1903iq's extract.py as the input of replay.cpp: the bellows' landings, the boss's health, the own defensives pressed, the raid cooldowns spent."""
import sys,pickle
f=open(sys.argv[1],'w');n=0;NAME={'Astral':'Astral','DbtS':'DbtS','Feint':'Feint','SurvInst':'SurvInst','Barkskin':'Barkskin'}
for a in sys.argv[2:]:
    for p in pickle.load(open(a,'rb')):
        if len(p['bel'])<5 or not p['boss']: continue
        n+=1;print('pull',p['lab'],n,p['party'],p['res'],file=f);print('land',*[round(b*1000) for b in p['bel']],file=f)
        mx=max(h for _,h in p['boss']);last=-9;pts=[]
        for x,h in sorted(p['boss']):
            if x>last+1 and x>0: pts+=[round(x*1000),round(h/mx*1e6)];last=x
        print('boss',*pts,file=f)
        for x,s,k in sorted(p['own']):
            if k in NAME: print('own',k,round(x*1000),file=f)
        for x,s,k in p['raid']:
            if x<0 and k in('HTT','SLT','Rally'): print('spent',k,round(x*1000),file=f)
            elif k in('HTT','SLT','Rally'):
                b=min(range(len(p['bel'])),key=lambda i:abs(p['bel'][i]-x-1.5));print('real',k,b+1 if p['bel'][b]-9<x<p['bel'][b]+3.5 else 0,file=f)
print(n,'pulls')
