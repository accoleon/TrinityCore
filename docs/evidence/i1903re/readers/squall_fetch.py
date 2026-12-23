"""squall_fetch.py PICKLES: The Winter Squall in the recorded +24 keys: damage on it per 10 s and what is left, the puller's fetches, and in bb the hits of its cloud 1309964 on Elemental and Arms with Holy's heals around the fetch."""
import pickle,sys
A=lambda e:e[4].get('amount') or 0
for k in('ba','bb','bc','bd'):
    P=pickle.load(open(f'{sys.argv[1]}/{k}.pkl','rb')); m=P['mem']; ev=P['ev']
    D=[e for e in ev if (e[2],e[3])==('damage','done') and e[4].get('target')=='The Winter Squall']
    a,z=D[0][0],D[-1][0]; tot=sum(map(A,D)); s=0
    print(f'== {k}: struck {a:.0f}-{z:.0f} s, {tot/1e6:.1f} M; members killed by 1309964:',[(round(e[0],1),m.get(e[1])) for e in ev if (e[2],e[3])==('damage','taken') and e[4].get('spell')==1309964 and e[4]['hp']==0])
    for t in range(int(a),int(z)+1,10):
        d=sum(A(e) for e in D if t<=e[0]<t+10); o=sum(A(e) for e in ev if (e[2],e[3])==('damage','done') and t<=e[0]<t+10)-d; s+=d
        print(f'   {t} Squall {d/1e6:.2f} M, others {o/1e6:.2f} M, left {100*(1-s/tot):.0f}%')
    print('   puller:',[(round(e[0],1),e[4]['result']) for e in ev if a<e[0]<z+3 and (e[2],e[3])==('pull','chain') and m.get(e[1])=='Blood' and e[4].get('result') in('target','draw','regroup','collapse_begin')])
    if k!='bb': continue
    for e in ev:
        if not 1496<e[0]<1519.3: continue
        w=m.get(e[1])
        if (e[2],e[3])==('damage','taken') and w in('Elemental','Arms') and e[4].get('spell')==1309964: print(f"   {e[0]:.1f} {w} hit, {100*e[4]['hp']/e[4]['max_hp']:.0f}% left")
        elif (e[2],e[3])==('heal','done') and w=='Holy' and A(e)>60000: print(f"   {e[0]:.1f}    Holy heals {e[4].get('target')} {A(e)//1000}k ({e[4].get('spell')})")
