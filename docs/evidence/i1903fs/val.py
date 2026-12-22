"""val.py FILE: the replay against the record with the archived rotation"""
import pickle,sys,collections,statistics as st; sys.path.insert(0,'/tmp/fs'); import sim
G=[g for g in pickle.load(open('/tmp/fs/G.pkl','rb')) if g['mx']>=7]; R=sim.Rows(sys.argv[1]); fx=len(sys.argv)>2
c=collections.Counter(); e=r=re_=rr=T=0; D=collections.Counter(); low=collections.Counter(); ce=collections.Counter(); cr=collections.Counter()
for i,g in enumerate(G):
    end=g['first'] or g['n']; s=sim.Sim(g,R,seed=i,fixes=fx).run(end); T+=min(end,g['n']); c+=s.cnt; e+=s.eff; r+=s.raw; ce+=s.ceff; cr+=s.craw; low+=s.low
    re_+=sum(h[3] for h in g['eff'] if h[0]<end); rr+=sum(h[3]+h[4] for h in g['eff'] if h[0]<end); D[len(s.dead)>0]+=1
print(len(G),'gathers',round(T),'s; effective k/s replay',round(e/T/1e3),'record',round(re_/T/1e3),'; with overhealing',round(r/T/1e3),round(rr/T/1e3)); print('casts a minute',{sim_n:round(60*v/T,1) for sim_n,v in c.most_common()}); print('a member died before the recorded first death',D); print({k:(round(ce[k]/T/1e3,1),round(cr[k]/T/1e3,1)) for k in cr}); print('lowest member, s',low)
