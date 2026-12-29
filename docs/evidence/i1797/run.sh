#!/bin/bash
# run.sh <label>: one stage run of the stage file, its .out kept as <label>.out, the refusals logged during it, the check.
cd /home/accoleon/wowmidnight
D=stacks/active/i1797/tree/docs/evidence/i1797
L=stacks/active/i1797/logs/worldserver
mark=$(wc -l < $L/Server.log); bmark=$(wc -l < $L/Bots.log)
./stack.sh stage i1797 stacks/active/i1797/tree/docs/evidence/i1797/nekzali-restage.stage > /tmp/i1797-$1.log 2>&1
echo "stage rc=$?"
cp $L/stage/nekzali-restage.stage.out $D/$1.out
grep "done:" $D/$1.out
grep "raid Fetrus" $D/$1.out | sed 's/ raid Fetrus,[^ ]*/ raid .../'
grep -m1 "left the finder run" $D/$1.out
{ tail -n +$((mark+1)) $L/Server.log; tail -n +$((bmark+1)) $L/Bots.log; } > /tmp/i1797-$1-window.log
grep -E "refused the teleport|finder entry refused|ASSERTION|Staged again|Staged group|made for dungeon|does not have a valid group" /tmp/i1797-$1-window.log > $D/$1.log
echo "refused=$(grep -cE 'refused the teleport|finder entry refused' $D/$1.log) assertions=$(grep -c ASSERT $D/$1.log)"
grep -E "Staged again|made for dungeon|Staged group .*entered" $D/$1.log
