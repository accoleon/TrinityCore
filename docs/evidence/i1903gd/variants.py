"""variants.py SEEDS NAME ...: rotation files made from the merged one, played on the fights. Half 0 of the parties chooses, half 1 is held out."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dev
BASE = dev.TMP + '/264_base.dsl'; src = open(BASE).read()
MID = 'when knows(114052) and ready(114052) and in_combat and group_members < 10 and not has_aura(114052)'
LOW = '# Item 1033: pre-Riptide:'
HIGH = '# A party-wide hit on its way (two or more members other than the tank projected'
for a in (MID, LOW, HIGH): assert src.count(a) == 1, a
def safe(P, H, hit=1): return f'count(party_members, alive and (projected_hp_pct < {P} or hp_pct <= {H})) == 0' + (' and party_hit_ms(25) < 0' if hit else '')
C = 'in_combat and victim and group_members < 10 and self_mana_pct >= 20'
def fs(s, few=1): return f'when knows(470411) and ready(470411) and {C} and not dot_still_running(188389)' + (' and (target_enemies_within(10) <= 2 or is_moving)' if few else '') + f' and {s} -> cast 470411 victim\n'
def surge(s): return f'when knows(51505) and ready(51505) and {C} and has_aura(77762) and {s} -> cast 51505 victim\n'
def lvb(s): return f'when knows(51505) and ready(51505) and {C} and target_enemies_within(10) <= 2 and target_aura(188389) and {s} -> cast 51505 victim\n'
def cl(s): return f'when knows(188443) and ready(188443) and {C} and target_enemies_within(10) >= 3 and {s} -> cast 188443 victim\n'
def lb(s): return f'when knows(188196) and ready(188196) and {C} and target_enemies_within(10) <= 2 and {s} -> cast 188196 victim\n'
def put(anchor, rows): return src.replace(anchor, rows + anchor)
V = {'base': src}
for n, a in (('m', MID), ('l', LOW), ('h', HIGH)):
    for P, H in ((50, 40), (60, 50), (70, 60), (80, 70)):
        s = safe(P, H); V[f'{n}I{P}'] = put(a, surge(s) + fs(s)); V[f'{n}V{P}'] = put(a, surge(s) + fs(s) + lvb(safe(max(P, 60), max(H, 50))))
        V[f'{n}A{P}'] = put(a, surge(s) + fs(s) + lvb(s) + cl(s)); V[f'{n}F{P}'] = put(a, surge(s) + fs(s) + lvb(s) + cl(s) + lb(s))
TOT = ' and not (ready(444995) and pull_gather == 0)'
def tot(r, x=TOT): return r.replace(' -> cast', x + ' -> cast')
BF = 'when knows(33697) and ready(33697) and in_combat and group_members < 10 and pull_gather != 1 and (stand_ms > 0 or encounter_in_progress or (victim and target_enemies_within(10) >= 5)) -> cast 33697 self\n'
s7 = safe(70, 60)
V['W1'] = put(HIGH, surge(s7) + fs(s7) + tot(lvb(s7)) + tot(cl(s7)))
V['W2'] = put(HIGH, surge(s7) + fs(s7) + tot(lvb(s7)) + tot(cl(s7), TOT + ' and not ready(5394)'))
V['W3'] = put(HIGH, BF + surge(s7) + fs(s7) + tot(lvb(s7)) + tot(cl(s7)))
s4 = s7 + ' and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 25) == 0'
V['W4'] = put(HIGH, surge(s4) + fs(s4) + tot(lvb(s4)) + tot(cl(s4)))
s5 = safe(70, 70); V['W5'] = put(HIGH, surge(s5) + fs(s5) + tot(lvb(s5)) + tot(cl(s5)))
s6 = safe(75, 65); V['W6'] = put(HIGH, surge(s7) + fs(s7) + tot(lvb(s6)) + tot(cl(s6)))
V['W7'] = put(HIGH, surge(s7) + fs(s7) + tot(lvb(s7)) + tot(cl(safe(80, 70))))
if __name__ == '__main__':
    n = int(sys.argv[1]); names = [x for x in sys.argv[2:] if x in V]; F = []
    for x in names: p = f'{dev.TMP}/264_{x}.dsl'; open(p, 'w').write(V[x]); F.append(p)
    dev.table(F, ['trash', 'trash200', 'trash300', 'trash400', 'boss', 'boss115'], n)
