#!/bin/sh
# variants.sh: which part of the rule carries the effect, how the result moves with the replay's own assumptions. Finished Earth Bolts and Healing
# Breezes a minute in generated gathers of 1, 2, 3, 4 Tenders (110 s, 400 each), and finished recorded casts. build.sh and replay.py first.
cd "$(dirname "$0")/../../.."; E=docs/evidence/i1903fn; V=/tmp/fn/var; mkdir -p $V
run() { printf '%-62s' "$1"; for t in 1 2 3 4; do $2 gather /tmp/fn/pool.txt ${3:-11} $t 110 400 | awk '/bolt/{b=$NF} /breeze/{h=$NF} END{printf " %5.1f %4.1f |", b, h}'; done; echo " $($2 replay /tmp/fn/casts.txt | awk '$3=="f"' | wc -l)"; }
var() { # label, base (old|new), sed on the planner, sed on the replay
    rm -f $V/*; cp /tmp/fn/$2/* $V/; sed "$4" $E/sim.cpp > $V/sim.cpp; sed -i "$3" $V/BotKickPlanner.cpp
    cmp -s $V/BotKickPlanner.cpp /tmp/fn/$2/BotKickPlanner.cpp && cmp -s $V/sim.cpp $E/sim.cpp && { echo "$1: pattern did not match"; return; }
    g++ -std=c++23 -O2 -w $([ $2 = old ] && echo -DOLD_PLAN) -I$V -I/tmp/fn/inc $V/sim.cpp $V/BotKickPlanner.cpp $V/BotOrderBoard.cpp -o /tmp/fn/sim_var && run "$1" /tmp/fn/sim_var; }
printf '%-62s     1 Tender |   2 Tenders |   3 Tenders |   4 Tenders | recorded\n' "finished a minute: Earth Bolt, Healing Breeze"
for s in 11 12 13; do run "merged planner, seed $s" /tmp/fn/sim_old $s; run "this branch, seed $s" /tmp/fn/sim_new $s; done
var "branch without the hand-over and the freed stops" new 's/return kicker && kicker->Alive && !kicker->CooldownLeftMs.*/return true;/;/^    bool KicksInTime/,/^    }/s/if (!kicker || .*/return true;/' ''
var "branch without the area stop's held casts" new 's/return open + held \* KEPT_INTERRUPT/return area \&\& std::count_if(covers.begin(), covers.end(), [](StopCast const\& c) { return !c.Held; }) < 2 ? 0.0f : open/' ''
var "branch, Leg Sweep not kept for casts" new 's/return casters >= 2 .*/return false;/' ''
for h in 0 600 1600; do for b in old new; do var "$b, hold $h ms" $b "s/HOLD_MS = 1200/HOLD_MS = $h/;s/std::min(HOLD_MS, castMs \/ 2)/std::min(HOLD_MS, castMs)/" ''; done; done
for m in 0.0 0.10 0.20; do for b in old new; do var "$b, a member misses its order in $m of casts" $b '' "s/Miss = 0.03/Miss = $m/"; done; done
for b in old new; do var "$b, no control spell in the party" $b '' 's/q.StopBack\[i\] = i == 3 .*/q.StopBack[i] = 4000000000u;/'; done
