from g import *
# when the stand clock starts relative to regroup, tank within 10yd of stand, near>=5
for q in gathers(1):
    t0=q['t0'];R=q['R']
    reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0]
    if not reg: continue
    reg=reg[0]
    r=[(round(t-reg,1),k[5:]+':'+str(d.get('result'))) for t,g,k,x,y,d in R if g==q['tank'] and k in('pull.secure','pull.chain','pull.stand') and reg-.1<=t<=reg+16 and d.get('result') not in('target','party_approach')]
    S=[(t-reg,d) for t,g,k,x,y,d in R if k=='pull.stand_pack' and reg<=t<=reg+25]
    n5=next((round(a,1) for a,d in S if d.get('near',0)>=5),None); s0=next((round(a,1) for a,d in S if d['s']>=0),None); n10=next((round(a,1) for a,d in S if d.get('near',0)>=10),None)
    gate=sorted({d.get('gate') for a,d in S})
    print(q['run'],q['party'],'clock',s0,'near5',n5,'near10',n10,'arrive',next((round(a,1) for a,d in S if not d.get('tank_moving')),None),r[:9])
