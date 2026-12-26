import base,mark,sec,sys,json,collections as C
for d in('sp',):
    for S in base.keys(d):
        if any(t<=S['to'] for t,g in S['dead']): continue
        m=mark.marks(S);o=S['from'];R=sec.seconds(S);sh=[(round(e[0]-o,1),e[4].get('phase'),e[4].get('was'),e[4].get('spell')) for e in S['ev'] if e[2]=='shelter' and e[3]=='phase' and -5<=e[0]-o<=m['avatar']]
        print(S['label'],'stand',round(m['stand']),'phases',sh[:6],'M/s by 5 s from stand',[round(sum(r['dmg'] for r in R[i:i+5])/5e6,1) for i in range(int(m['stand']),int(m['stand'])+60,5)])
L=json.load(open(base.W+'logs.json'))
print('logs')
for r in ('22980036','26968381','27177711','26582959','27217303','23351536','24953478','27700909','24460440','27263458'):
    S=base.log(r);m=mark.marks(S);o=S['from'];R=sec.seconds(S)
    sq=[(round(e[0]-o,1),e[1],e[2]) for e in S['enemy'] if S['unit'].get(e[3],(0,''))[1]=='The Winter Squall' and e[0]-o<100]
    print(r,'stand',round(m['stand']),'M/s',[round(sum(x['dmg'] for x in R[i:i+5])/5e6,1) for i in range(max(0,int(m['stand'])),max(0,int(m['stand']))+60,5)],'Squall casts',sq[:7])
