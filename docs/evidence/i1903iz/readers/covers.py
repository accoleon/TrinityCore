"""covers.py FILES: the raid cooldown plan at bellow 2 and 3 of each first pull: bellow -> cooldown (cover), and the own defensives that stood at bellows 4 and 5."""
import pickle,sys
SP={108280:'HTT',98008:'SLT',97462:'Rally'}
for f in sys.argv[1:]:
    for p in pickle.load(open(f,'rb')):
        if p['nth']!=1 or len(p['bel'])<5: continue
        o=[]
        for lo,hi in((44,49),(84,92),(124,130)):
            R={}
            for x,d in p['plan']:
                if lo<x<hi and d.get('what') in('plan','expected'):
                    n=round((x+d['eta_ms']/1000-9)/40.1)+1;R[n]=(SP.get(d['spell']),round(d['cover'],2))
            o.append(' '.join(f"{n}:{v[0]}({v[1]})" for n,v in sorted(R.items())))
        st=[]
        for n in(2,3,4,5,6):
            if len(p['bel'])<n: continue
            b=p['bel'][n-1];st.append(f"{n}:"+','.join(sorted({k+('' if x<b else '+') for x,s,k in p['own'] if b-7<x<b+4 and k in('Astral','DbtS','Barkskin','SurvInst','Feint')})))
        print(p['lab'],p['party'],' | '.join(o),'||',' '.join(st))
