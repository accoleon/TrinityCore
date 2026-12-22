"""How many of three dealers each walk rule sends to a Starvation Effigy away from the stack, by distance, enemies fighting and the time
until the stack would turn to it. old: `BotTargetPlan::WorthWalk`, the rule in the tree. new: a rule by set of walkers, each charged its own
share, tried and left out. Key +24: Effigy 4.0M health, a dealer 180k a second on one enemy (aoe_exp.txt)."""
import math
LOSS, PER, NEXT, STACKS, HP, ONE, EXP, FIGHT = 15, 6, 6, 4, 4.0e6, 180e3, 0.6, 0.3
def harm(live): return LOSS * sum(min(1 + math.floor((live * s - NEXT) / PER), STACKS) for s in (.7, .85, 1, 1.15, 1.3) if live * s >= NEXT) / 5
def old(yd, n, wait):
    rate = 3 * ONE * n ** EXP; kill = HP / (rate * min(1.4 / n, 1)); walk = yd / 7
    return 3 if harm(walk + kill) + 2 * walk * FIGHT * n < harm(wait + min(walk, 1.0) + kill) else 0
def new(yd, n, wait, step):
    walk = yd / 7; costs = [harm(wait + 1.0 + HP / (3 * ONE))]
    for w in (1, 2, 3):
        kill = HP / (w * ONE); costs.append(harm(walk + kill) + w / 3 * (2 * walk + kill) * FIGHT * n)
    best = min(range(1, 4), key=lambda w: costs[w])
    return best if costs[best] + step < costs[0] else 0
for wait in (10, 20, 40, 60):
    print('stack turns to it after %d s' % wait); print('  fighting   ' + ' '.join('%7dyd' % y for y in (10, 15, 20, 30, 40, 60)))
    for n in (2, 4, 6, 10, 16): print('  %2d old/new  ' % n + ' '.join('%9s' % ('%d / %d' % (old(y, n, wait), new(y, n, wait, LOSS / 5))) for y in (10, 15, 20, 30, 40, 60)))
