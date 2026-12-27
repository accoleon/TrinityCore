#!/bin/bash
# seq.sh : waits for the parent's build, deploys both slices one after the other, plays the four sets, reads them
W=/home/accoleon/wowmidnight-runtime/i1914m-work; cd /home/accoleon/wowmidnight
for p in $(pgrep -f 'tools/fpbuild.sh i1914mb'); do tail --pid=$p -f /dev/null; done
grep -q 'build exit 0' $W/fp-i1914mb.log || { echo "parent build failed"; exit 1; }
for S in i1914m i1914mb; do
  ./stack.sh up $S > $W/deploy-$S.log 2>&1; ./dev-loop.sh --stack $S --force >> $W/deploy-$S.log 2>&1; X=$?
  ./stack.sh down $S >> $W/deploy-$S.log 2>&1
  [ $X = 0 ] || { echo "deploy $S failed"; tail -5 $W/deploy-$S.log; exit 1; }
  grep 'running revision ok' $W/deploy-$S.log; grep CXX_FLAGS_RELEASE: stacks/active/$S/build/CMakeCache.txt
done
for r in "i1914m s1-with" "i1914mb s2-without" "i1914mb s3-without" "i1914m s4-with"; do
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
