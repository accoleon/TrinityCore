"""refspirit.py refs2.pkl: the first Spirit of Hunger 245855 of every stored reference: when it is first hit, where, by whom, what is alive with it, its life; and the same for each later one."""
import pickle,sys,math,statistics as st
R=pickle.load(open(sys.argv[1],'rb'))
PATH=[(4300.12,-5078),(4308.75,-5053.17),(4316.55,-5015.4),(4300.33,-5094.36),(4296.27,-5114.47),(4299.5,-5130.6)]
al=lambda c,t:c['first']<=t and (c['dead'] or c['last'])>=t
rows=[]
for x,r in sorted(R.items(),key=lambda i:-i[1]['level']):
    cr=r['creatures']; S=sorted((k for k,c in cr.items() if c['entry']==245855),key=lambda k:cr[k]['first'])
    first=min(c['first'] for c in cr.values() if c['entry'] in(241813,241814,241816,241808,241809,245855))
    out=[]
    for n,k in enumerate(S[:1]):
        c=cr[k];a=c['first'];b=c['dead'] or c['last'];h=c['hp'][0] if c['hp'] else (0,0,0,0)
        oth=[z for q,z in cr.items() if q!=k and z['entry']!=245567]
        fought=sum(1 for z in oth if z['first']<=a and (z['dead'] or z['last'])>a); in5=sum(1 for z in oth if z['first']<=a+5 and (z['dead'] or z['last'])>a)
        ln=sum(d[4] for d in r['damage'] if a<=d[0]<=b); sp=sum(d[4] for d in r['damage'] if d[3]==k)
        by=[d for d in r['damage'] if d[3]==k][0]
        print('+%-2d %s key first hit %5.1f | Spirit first hit %5.1f at (%.0f,%.0f), by %-12s | fighting then %2d, 5 s later %2d | life %5.1f | max %.1fM taken %.1fM | party %.2fM/s share %.0f%%'%(r['level'],x,first,a,h[2],h[3],r['players'][by[1]]['spec'].split('-')[-1],fought,in5,b-a,c['max']/1e6,c['taken']/1e6,ln/(b-a)/1e6,100*sp/ln))
        rows.append((a-first,in5,b-a))
print('after the first hit of the key: median %.1f s (%.1f-%.1f); creatures beside it 5 s later median %d (%d-%d)'%(st.median(q[0] for q in rows),min(q[0] for q in rows),max(q[0] for q in rows),st.median(q[1] for q in rows),min(q[1] for q in rows),max(q[1] for q in rows)))
