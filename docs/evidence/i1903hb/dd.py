"""every death in the staged runs: who, when after the stand, what hit in the last 6 s, and where the tank was / who the killer had attacked before"""
import g,math,collections as C
for q in g.gathers(1):
    R=q['R'];M=q['p']['members'];tk=q['tank']
    st=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='stand'];end=R[-1][0]
    ch=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin']
    print(q['run'],q['party'],'stand %.0f'%st[0],'begins',[round(t-st[0]) for t in ch],'recorded to stand+%.0f'%(end-st[0]))
    pos={}
    for t,gg,k,x,y,d in R:
        if x: pos[gg]=(x,y)
        if k=='death.died' and gg in M:
            hits=C.Counter()
            for t2,g2,k2,x2,y2,d2 in R:
                if g2==gg and k2=='damage.taken' and t-6<=t2<=t: hits[(d2.get('source') or d2.get('source_name') or d2.get('source_entry'),d2['kind'] if d2['kind']=='melee' else d2.get('spell_name') or d2.get('spell'))]+=round(100*d2['health_removed']/d2['max_hp'])
            tp=pos.get(tk);print('   %s stand+%.0f tank %.0f yd'%(M[gg],t-st[0],math.dist(pos[gg],tp) if tp and gg in pos else -1),hits.most_common(5))
