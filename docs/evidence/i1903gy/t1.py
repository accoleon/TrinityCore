from g import *
for q in gathers():
    R=q['R'];t0=q['t0'];M=q['p']['members'];tk=q['tank']
    eng=[(t,d['victim'][:4],d['entry']) for t,g,k,x,y,d in R if k=='pull.engaged' and t0-1<=t<=q['end']]
    chain=[(t,d['result']) for t,g,k,x,y,d in R if k=='pull.chain' and t0-1<=t<=q['end']]
    reg=[t for t,r in chain if r=='regroup']
    sp=[(t,d) for t,g,k,x,y,d in R if k=='pull.stand_pack' and t0-1<=t<=q['end']]
    st=[(t,d.get('result')) for t,g,k,x,y,d in R if k=='pull.stand' and t0-1<=t<=q['end']]
    D=q['deaths']
    print(q['run'],q['party'],q['i'],'t0 %.0f'%t0,'chosen',q['dec'].get('chosen'),'eng %d'%len(eng),'first %.1f last %.1f'%(eng[0][0]-t0,eng[-1][0]-t0) if eng else '-','regroup',['%.1f'%(x-t0) for x in reg[:3]],'stand0',[(round(a-t0,1),b) for a,b in st[:3]],'deaths',[(round(t-t0,1),M[g]) for t,g in D[:4]],'end %.0f'%(q['end']-t0))
