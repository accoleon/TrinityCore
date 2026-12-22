"""round4.py SEEDS: the block of round 3 and stricter conditions (X5 is 264_new.dsl), each against the merged rows"""
import sys, os, subprocess; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dev, random, collections
s=open(dev.TMP + '/264_new.dsl').read(); S='count(party_members, alive and (projected_hp_pct < 70 or hp_pct <= 60)) == 0 and party_hit_ms(25) < 0'
D='count(party_members, alive and (projected_hp_pct < 70 or hp_pct <= 60 or (role != tank and projected_hp_pct < 80))) == 0 and party_hit_ms(25) < 0'
s=s.replace(' or (role != tank and projected_hp_pct < 85))) == 0',')) == 0'); assert s.count(S)==4
X={'W3':s,'X1':s.replace(S,D),'X2':s.replace(S,S+' and party_incoming_pct(6000) < 200'),'X4':s.replace(S,S+' and party_incoming_pct(6000) < 150')}
X['X3']='\n'.join(l.replace(S,D) if '-> cast 51505 victim' in l and 'target_aura_remaining' in l or '-> cast 188443 victim' in l and '>= 3' in l else l for l in s.split('\n'))
X['X5']=X['X1'].replace('projected_hp_pct < 80','projected_hp_pct < 85')
if __name__=='__main__':
    n=int(sys.argv[1]); F=[dev.TMP + '/264_base.dsl']
    for k,v in X.items():
        assert k=='W3' or v!=s,k; open(f'{dev.TMP}/264_{k}.dsl','w').write(v); F.append(f'{dev.TMP}/264_{k}.dsl')
    K=['trash','trash200','trash300','trash400','boss','boss115']; R=dev.table(F,K,n,show=False)
    for h in (0,1):
        print('chosen on' if h==0 else 'held out')
        for f in F[1:]:
            row=[]
            for k in K:
                a=[x for x in R[F[0],k,''] if x['h']==h]; b=[x for x in R[f,k,''] if x['h']==h]; m=len(a)//n
                fd=lambda v,g: [sum(g(v[s*m+i]) for s in range(n))/n for i in range(m)]
                g=lambda x:100*x['died']; d=[y-x for x,y in zip(fd(a,g),fd(b,g))]; e=(sum((x-sum(d)/m)**2 for x in d)/m/m)**.5; g2=lambda x:100*(x['who'] in('h','d')); d2=[y-x for x,y in zip(fd(a,g2),fd(b,g2))]
                g=lambda x:x['dmg']/x['t']/1e3; dm=sum(fd(b,g))/m-sum(fd(a,g))/m
                row.append(f'{k} died {sum(d)/m:+.1f}+-{e:.1f} (h,d {sum(d2)/m:+.1f}) dmg {dm:+.1f}')
            print(f.split('_')[-1][:-4].rjust(4),' | '.join(row),flush=True)
