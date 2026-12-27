#!/bin/bash
# seq2.sh : both slices recreated (a slice takes one set of keys), rebuilt and deployed, then sets 3 and 4, then the tables
W=/home/accoleon/wowmidnight-runtime/i1914m-work; cd /home/accoleon/wowmidnight
declare -A REV=([i1914mb]=763d86467ad [i1914m]=f43fc493e37)
for S in i1914mb i1914m; do
  ./stack.sh rm $S --keep-branch > $W/re-$S.log 2>&1 || { echo "rm $S failed"; tail -5 $W/re-$S.log; exit 1; }
  ./stack.sh new $S --bots 0 --max 1 --from ${REV[$S]} --no-start --no-sweep >> $W/re-$S.log 2>&1 || { echo "new $S failed"; tail -5 $W/re-$S.log; exit 1; }
  cp -a $W/configs-$S/. stacks/active/$S/configs/
  [ "$(git -C stacks/active/$S/tree rev-parse --short=11 HEAD)" = ${REV[$S]} ] || { echo "$S tree at wrong revision"; exit 1; }
done
for S in i1914mb i1914m; do $W/tools/fpbuild.sh $S > $W/fp-$S.log 2>&1 & done; wait
for S in i1914mb i1914m; do
  grep -q 'build exit 0' $W/fp-$S.log || { echo "$S build failed"; exit 1; }
  ./stack.sh up $S > $W/deploy-$S.log 2>&1; ./dev-loop.sh --stack $S --force >> $W/deploy-$S.log 2>&1; X=$?
  ./stack.sh down $S >> $W/deploy-$S.log 2>&1
  [ $X = 0 ] || { echo "deploy $S failed"; tail -5 $W/deploy-$S.log; exit 1; }
  grep 'running revision ok' $W/deploy-$S.log
done
for r in "i1914mb s3-without" "i1914m s4-with"; do
  set -- $r; echo "== $r $(date +%T)"
  /home/accoleon/wowmidnight-runtime/wave-slot.sh $W/tools/set.sh $1 $2 > $W/$2.run.log 2>&1; echo "set exit $? $(date +%T)"; tail -4 $W/$2.run.log
  [ -s $W/$2/ev.sqlite ] && [ -s $W/$2/prof.raw ] || { echo "set $2 has no data"; exit 1; }
done
cd $W
D="s1-with s2-without s3-without s4-with"
python3 tools/persec4.py with1=s1-with without1=s2-without without2=s3-without with2=s4-with > persec.txt 2>&1
python3 tools/rate.py $D > rate.txt 2>&1
python3 tools/cmp4.py s1-with/ev.sqlite s2-without/ev.sqlite s3-without/ev.sqlite s4-with/ev.sqlite > behave.txt 2>&1
python3 tools/errors.py $D > errors.txt 2>&1
echo "all done $(date +%T)"
