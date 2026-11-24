#!/usr/bin/env bash
# Item 1184: a forced fight during the hold - once <bot>'s target layer reports an elite approach hold (`.bots target`
# answers the hold's noop rule), `.bots enemycast <bot> 28577 0 4` summons a Citizen of Havenshire attacking it.
# usage: force.sh <bot>
set -u
B=$1
S=slice-i1184
cd /home/accoleon/wowmidnight
tools/observe/observe $S wait --console ".bots target $B" --grep "approach: hold [0-9]+ elite" --interval 1 --timeout 540 || exit 1
tools/observe/observe $S console ".bots enemycast $B 28577 0 4"
