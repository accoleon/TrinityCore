"""conceal.py PICKLES: every passage walked under a concealment: how long the shroud (15 s) outlived the passage's end, and the hits on members who are not the tank from then to its end,
and 15 s after it, with the tank's taunts whose target struck a member within the taunt's 3 s."""
import pickle,sys,os,json
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(f'{sys.argv[1]}/{f}','rb')); ev=P['ev']; tank=[g for g,m in P['mem'].items() if m in('Blood','Brewmaster')][0]
    cast=None
    for t,g,a,b,q,x,z in ev:
        if a=='passage' and b=='cast' and q.get('spell')==114018: cast=t
        if a=='passage' and b=='result' and q.get('means')=='conceal' and cast:
            end=cast+15
            def hits(u,v): 
                H=[e for e in ev if e[2]=='damage' and e[3]=='taken' and u<=e[0]<v and e[4].get('source_entry') and e[1] in P['mem']]
                return len([e for e in H if e[1]==tank]),len([e for e in H if e[1]!=tank])
            print(P['s'],P['lv'],round(t,1),q['result'],'shroud left',round(end-t,1),'s; creature hits (tank, others) until its end',hits(t,end),'the same length after',hits(end,end+max(0,end-t)),
             'deaths',[(round(e[0]-t),P['mem'][e[1]]) for e in ev if e[2]=='death' and e[3]=='died' and t<=e[0]<t+25])
            cast=None
