import re,collections,statistics as st
L=[l for l in open('dmg.log') if 'owner Saedragliaxe' in l]
f=lambda l,k: re.search(r'\b'+k+r' (\S+)',l).group(1)
ELIG={193315,197834,8676,2098,462140,462239,462240,441144,57841,57842,86392,185763,315341,1265918,51690}
INELIG={1306635,1306639,1286970,1306624,127802,331850,429951,271881,1310209,1287663,1305395}
before=[];after_nf=[];after_ff=[];src=None;dropped=0;bysrc=collections.Counter()
for l in L:
  sp=int(f(l,'spell'))
  if sp==22482:
    b=int(f(l,'base')); before.append(b)
    s=src[0] if src else None
    # a copy whose ratio to the preceding line is not ~0.3/0.6 came from an unlogged white swing
    swing = not src or not (0.25 < b/max(src[1],1) < 0.7)
    if not swing and s in INELIG: dropped+=1; continue
    bysrc['swing' if swing else s]+=1
    after_nf.append(b*1.125); after_ff.append(b*1.125*1.25)
  elif sp in (8680,2818,315585): continue
  else: src=(sp,int(f(l,'post')))
print('party e copies before',len(before),'median',int(st.median(before)))
print('after: dropped (ineligible source)',dropped,'kept',len(after_nf),'median x1.125',int(st.median(after_nf)),'with Nimble Flurry x1.25',int(st.median(after_ff)))
print('kept by source',bysrc.most_common(12))
# Main Gauche: sources before and after
mgprev=collections.Counter(); sp_list=[int(f(l,'spell')) for l in L]
for i,s in enumerate(sp_list):
  if s==86392:
    j=i-1
    while j>=0 and sp_list[j] in (8680,22482): j-=1
    mgprev[sp_list[j] if j>=0 else None]+=1
MGOK={193315,197834,8676,2098,462140,462239,462240,441144,271881,57841}
kept=sum(n for s,n in mgprev.items() if s in MGOK or s==86392)
print('MG before',sum(mgprev.values()),'after (eligible logged sources + white swings, before off-hand removal)',kept)
