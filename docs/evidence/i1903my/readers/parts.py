import pickle,sys,re,statistics as S,collections as C
sys.argv=['x','.']; sys.path[:0]=['/home/accoleon/wowmidnight/stacks/active/i1903my/tree/docs/evidence/i1903ml/readers']
from table import idle
R,O=pickle.load(open('bosses.pkl','rb')); REF='26968381'
B={};cur=None
for l in open('bt.txt'):
    m=re.match(r'=== (\S+) (\S+)',l)
    if m: cur=(m[1],m[2]); continue
    m=re.match(r'(ref|log|oursa|oursb)\s+n(\d+).*?total\s+(\d+)k boss\s+(\d+)k targets/s ([\d.]+)',l)
    if m and cur: B[cur+(m[1],)]=(int(m[3]),int(m[4]),float(m[5]))
def idl(v): 
    al=sum(b-a for x in v for a,b in x['alive']); return 100*sum(b-a for x in v for a,b in idle(x['casts'],x['alive']))/al if al else None
def inw(x): return [c for c in x['casts'] if any(a<=c[0]<=b for a,b in x['alive'])]
def cpm(v):
    al=sum(b-a for x in v for a,b in x['alive']); return 60*sum(len(inw(x)) for x in v)/al
def silent(v):
    s=al=0
    for x in v:
        al+=sum(b-a for a,b in x['alive']); w=[e[0] for e in x['ev'] if e[1]=='damage.done' and '"kind":"melee"' in e[2]]
        for a,b in idle(x['casts'],x['alive']):
            if b-a>2.5 and sum(a<=t<=b for t in w)/(b-a)>1: s+=b-a
    return 100*s/al
print(f"{'boss spec':24s} level  gap | carried creatures | idle above ref (of it silent) | damage per busy second || idle ours/ref, casts/min ours/ref")
for boss in('Hoardmonger','Sentinel','Nalorakk'):
    for sp in('Subtlety','Arms','Elemental'):
        k=next((c for c in B if c[0]==boss and c[1]==sp),None)
        if not k: print('missing',boss,sp); continue
        ref=[x for x in R if boss in x['boss'] and x['spec']==sp and x['run']==REF]
        for lv,side in(('20','oursa'),('24','oursb')):
            o=[x for x in O if boss in x['boss'] and x['spec']==sp and str(x['level'])==lv]
            if not o or (boss,sp,side) not in B: continue
            rt,rb,_=B[(boss,sp,'ref')]; ot,ob,_=B[(boss,sp,side)]
            ir,io=idl(ref),idl(o); gap=rt-ot; add=(rt-rb)-(ot-ob); idp=ob*(io-ir)/(100-io); si=silent(o) if sp=='Subtlety' else 0
            sp_=ob*si/(100-io)
            print(f"{boss+' '+sp:24s} +{lv}  {gap:4d} | {add:4d} | {idp:5.0f} ({sp_:3.0f}) | {gap-add-idp:5.0f} || {io:.0f}/{ir:.0f}  {cpm(o):.0f}/{cpm(ref):.0f}")
ids={'Shadow Blades':121471,'Shadow Dance':185313,'Secret Technique':280719,'potion':1236994,'Avatar':107574,'Recklessness':1719,'Colossus Smash':167105,'Bladestorm':227847,'Demolish':436358,'Ascendance':114050,'Stormkeeper':191634,'Fire Elemental':198067}
print('\ncasts on the global cooldown per boss kill (off-cooldown casts are not in these lists), ref / ours +20 / +24')
for boss in('Hoardmonger','Sentinel','Nalorakk'):
    for sp in('Subtlety','Arms','Elemental'):
        f=lambda v,i: round(sum(sum(c[2]==i for c in inw(x)) for x in v)/max(len(v),1),1)
        r=[x for x in R if boss in x['boss'] and x['spec']==sp and x['run']==REF]; a=[x for x in O if boss in x['boss'] and x['spec']==sp and str(x['level'])=='20']; b=[x for x in O if boss in x['boss'] and x['spec']==sp and str(x['level'])=='24']
        print(boss,sp,{n:(f(r,i),f(a,i),f(b,i)) for n,i in ids.items() if f(r,i)+f(a,i)+f(b,i)>0})
