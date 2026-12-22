"""the combined rows (c1-c5) and the ways to save Nature's Swiftness for danger (s4*)"""
L=open('/tmp/fs/264_ns.dsl').read().split('\n')
END='(projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20) or (hp_pct <= 50 and projected_hp_pct <= 35))'
H='any(party_members, alive and (hp_pct <= 75 or projected_hp_pct <= 55))'
ch3=lambda L:[l.replace('>= 15)) >= 2','>= 15)) >= 3') if 'not has_aura(114052) and mana_budget_pct >= 100' in l else l for l in L]
hst=lambda L:[l.replace(' ->',f' and {H} ->') if l.startswith('when knows(5394) and ready(5394)') and 'ready(5394) and in_combat' in l and 'has_aura(378081)' not in l else l for l in L]
end=lambda L:[l.replace(END,'(projected_hp_pct <= 10 or (hp_pct <= 80 and projected_hp_pct <= 35) or (hp_pct <= 60 and projected_hp_pct <= 45))') for l in L]
endns=lambda L:[end([l])[0] if l.startswith('when knows(378081)') else l for l in L]
def w(n,l): open(f'/tmp/fs/264_{n}.dsl','w').write('\n'.join(l))
w('c1',ch3(L)); w('c2',hst(ch3(L))); w('c3',end(ch3(L))); w('c4',end(hst(ch3(L)))); w('c5',endns(ch3(L)))
i=[k for k,l in enumerate(L) if l.startswith('when knows(378081)')]
A=[l.replace('stand_ms > 0 and not','stand_ms > 0 and stand_ms <= 4000 and not') if k==i[1] else l for k,l in enumerate(L)]; w('s4',A)
old='count(party_members, hp_pct <= 90) >= 3 or count(party_members, hp_pct <= 80) >= 1'; assert old in A[i[2]]
for n,p in(('s4a',70),('s4b',60),('s4c',50)): w(n,[l.replace(old,f'count(party_members, hp_pct <= {p}) >= 1') if k==i[2] else l for k,l in enumerate(A)])
