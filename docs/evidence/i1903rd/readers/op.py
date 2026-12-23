"""opening 0-60 s: hits on non tanks by striker 1238439 and thornclaw 1297699, stand time, creatures, healing"""
import pickle,collections as C
for d in('qr','qz'):
  for k in 'aa ab ac ad ba bb bc bd'.split():
    P=pickle.load(open(f"{d}/{k}.pkl","rb")); m=P['mem']; H=C.defaultdict(list); mx={}; kid=C.Counter(); low={}
    st=[]; eng=0; heal=C.Counter(); casts=[]; dd=[]
    for t,g,f,y,p,x,z in P['ev']:
        if t>62: break
        n=m.get(g,'-')[:4]
        if f=='damage' and y=='taken' and n not in('Bloo','-') and (p.get('source_entry')or 0)>200000:
            H[(n,p.get('spell'))].append((round(t,1),p.get('amount'),p.get('source_guid','')[-3:],p.get('absorbed'),p.get('hp') or p.get('hp_after')))
        if f=='pull' and y=='chain' and p.get('result') in('begin','stand','gathered'): st.append((p['result'],round(t,1),p.get('fighting'),p.get('alive')))
        if f=='pull' and y=='engaged': eng+=1
        if f=='death' and y=='died': dd.append((round(t,1),n,p.get('bot_max_hp')))
    print(d,k,st,'engaged',eng,'DIED',dd)
    print('    ',{f"{n}:{s}":(len(v),round(sum(a[1] or 0 for a in v)/1000)) for (n,s),v in sorted(H.items(),key=lambda q:-sum(a[1] or 0 for a in q[1]))[:9]})
