import base,mark
for d in('sp','sg'):
    for S in base.keys(d):
        if any(t<=S['to'] for t,g in S['dead']): continue
        m=mark.marks(S);o=S['from'];p=[(round(e[0]-o),e[4].get('result'),e[4].get('why'),e[4].get('creatures'),e[4].get('off_tank'),e[4].get('not_fighting'),round(e[4].get('fought_s') or 0),round(e[4].get('arrive_s') or 0),e[4].get('seconds')) for e in S['ev'] if e[2]=='pull' and e[3]=='leftover' and e[0]-o<m['avatar']+1]
        print(d,S['label'],{k:round(m[k] or 0) for k in('under3','avatar')},p[-4:])
