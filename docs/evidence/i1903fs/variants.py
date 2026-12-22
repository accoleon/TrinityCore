import re,sys
L=open('/tmp/fs/264_base.dsl').read().split('\n')
END='(projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))'
k=next(i for i,l in enumerate(L) if l.startswith('when knows(5394) and has_aura(1267089) and in_combat and group_members < 10 and not has_aura(378081)'))
ANY=f'any(party_members, alive and distance <= 40 and {END})'
NS=f'when knows(378081) and ready(378081) and in_combat and group_members < 10 and not has_aura(378081) and {ANY} -> cast 378081 self'
HST=f'when knows(5394) and ready(5394) and in_combat and group_members < 10 and not has_aura(378081) and {ANY} -> cast 5394 self'
stand=[i for i,l in enumerate(L) if l.startswith('when knows(378081) and ready(378081) and in_combat and stand_ms > 0')]
vig=[i for i,l in enumerate(L) if l.startswith('when knows(207401)') or ('party_hit_ms(25) >= 0' in l and '61295' in l and l.startswith('when'))]
hw=next(i for i,l in enumerate(L) if l.startswith('when knows(8004) and self_level >= 4 and ready(8004) and in_combat and group_members < 10 and any(party_members, role != tank and projected_hp_pct <= 60'))
def w(n,l): open(f'/tmp/fs/264_{n}.dsl','w').write('\n'.join(l))
ins=lambda l,i,*x:l[:i]+list(x)+l[i:]
w('ns',ins(L,k,NS)); w('hst',ins(L,k+3,HST)); w('hst0',ins(L,k+1,HST)); w('nshst',ins(L,k,NS)[:k+4]+[HST]+ins(L,k,NS)[k+4:])
w('nostand',[l for i,l in enumerate(L) if i not in stand]); w('ns_nostand',[l for i,l in enumerate(ins(L,k,NS)) if not l.startswith('when knows(378081) and ready(378081) and in_combat and stand_ms > 0')])
w('novig',[l for i,l in enumerate(L) if i not in vig])
CH='when knows(1064) and ready(1064) and in_combat and group_members < 10 and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or projected_loss_pct(2500) >= 15)) >= 3 and target_projected_hp_pct <= 90 -> cast 1064 party_member'
w('nohw',[l for i,l in enumerate(L) if i!=hw])
print(len(vig),len(stand))
L=open('/tmp/fs/264_ns.dsl').read().split('\n')
def w(n,l): open(f'/tmp/fs/264_{n}.dsl','w').write('\n'.join(l))
END='(projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))'
def ix(s,n=0): return [i for i,l in enumerate(L) if l.startswith('when') and s in l][n]
def rep(i,*x): return L[:i]+list(x)+L[i+1:]
ch2=ix('not has_aura(114052) and mana_budget_pct >= 100 and count(party_members, alive and distance <= 40 and (hp_pct <= 85 or projected_loss_pct(2500) >= 15)) >= 2')
w('tankhw',L[:ch2]+['when knows(8004) and ready(8004) and in_combat and group_members < 10 and group_tank and any(party_members, role == tank and projected_hp_pct <= 60) -> cast 8004 group_tank']+L[ch2:])
w('ch3',rep(ch2,L[ch2].replace('>= 15)) >= 2','>= 15)) >= 3')))
la=ix('lead_absorb'); w('nolead',rep(la))
w('end2',[l.replace(END,'(projected_hp_pct <= 10 or (hp_pct <= 80 and projected_hp_pct <= 35) or (hp_pct <= 60 and projected_hp_pct <= 45))') for l in L])
w('end3',[l.replace(END,'(projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 10) or (hp_pct <= 40 and projected_hp_pct <= 25))') for l in L])
ul=ix('knows(73685) and ready(73685) and in_combat and group_members < 10 and target_hp_pct <= 90'); w('ulsave',rep(ul,L[ul].replace('<= 90','<= 60')))
ss=ix('when knows(5394) and has_aura(1267089) and in_combat -> cast'); H='any(party_members, alive and (hp_pct <= 75 or projected_hp_pct <= 55))'
w('storm',rep(ss,L[ss].replace('in_combat ->',f'in_combat and {H} ->')))
hs=[i for i,l in enumerate(L) if l.startswith('when knows(5394) and ready(5394)')]; X=[l.replace(' ->',f' and {H} ->') if i in hs+[ss] else l for i,l in enumerate(L)]; w('hstsave',X)
rt=[i for i,l in enumerate(L) if l.startswith('when knows(61295) and self_level')]; w('rtsave',[l.replace('target_hp_pct <= 85','target_hp_pct <= 65') if i in rt else l for i,l in enumerate(L)])
print(ch2,la,ul,ss,hs,rt)
