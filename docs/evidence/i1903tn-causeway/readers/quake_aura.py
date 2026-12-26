"""quake_aura.py RAW.pkl...: when the logged players gain Earthquake's ground aura 1247367 after the last strike 1247366 on them, how long they hold it, and when its ticks come after the gain."""
import pickle,sys,collections as C
G=[];H=[];K=[]
for f in sys.argv[1:]:
    raw=pickle.load(open(f,'rb')); s=lambda e:(e['timestamp']-raw['zero'])/1000
    st=[(s(e),e['targetID']) for e in raw['T']['DamageTaken','Friendlies'] if e['abilityGameID']==1247366]
    au=[(s(e),e['targetID'],e['type']) for e in raw['T']['Debuffs','Friendlies'] if e.get('abilityGameID')==1247367]
    tk=[(s(e),e['targetID'],(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in raw['T']['DamageTaken','Friendlies'] if e['abilityGameID']==1247367]
    for t,w,y in au:
        if y!='applydebuff': continue
        p=[a for a,b in st if b==w and 0<=t-a<3]; r=[a for a,b,z in au if b==w and z=='removedebuff' and a>=t]; end=r[0] if r else None
        if p: G.append(round(t-p[-1],2))
        if end: H.append(round(end-t,2))
        q=[round(a-t,2) for a,b,v in tk if b==w and t<=a<=(end or t+30)+.05]
        if q or (end and end-t>.9): K.append((f[-12:-4],round(t),round((end or 0)-t,2),q))
    n=[(round(a,1),b) for a,b,v in tk]
print('gain after the strike',len(G),sorted(G)); print('held',len(H),sorted(H)); print('ticks after the gain',*K,sep='\n  ')
