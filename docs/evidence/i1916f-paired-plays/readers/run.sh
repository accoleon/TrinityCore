#!/bin/bash
# run.sh : build i1916fb (base) and i1916f (cand), two rounds of ten-minute plays side by side from one database snapshot each, readers, stacks down
W=/home/accoleon/wowmidnight-runtime/i1916f-work; R=/home/accoleon/wowmidnight; cd $R
A=stacks/active; declare -A N=([base]=i1916fb [cand]=i1916f)
say(){ echo "== $(date '+%F %T') $*"; }
snap(){ docker run --rm --network none -v $R/$A/$1:/s --entrypoint bash mysql:8.4 -c "$2"; }
say "wait for a build already running in i1916f"
while docker top wow-i1916f-builder 2>/dev/null | grep -q 'cmake --build'; do sleep 15; done
say build
for k in base cand; do ./dev-loop.sh --stack ${N[$k]} --build-only > $W/build.$k.log 2>&1 & P[${#P[@]}]=$!; done
for p in "${P[@]}"; do wait $p || { say "BUILD FAILED"; exit 1; }; done
say "snapshot, up, deploy"
for k in base cand; do s=${N[$k]}
  docker stop -t 120 wow-$s-db >/dev/null 2>&1
  snap $s 'test ! -e /s/mysql.start && cp -a --reflink=always /s/mysql /s/mysql.start' || { say "SNAPSHOT FAILED $s"; exit 1; }
done
for k in base cand; do s=${N[$k]}; ( ./stack.sh up $s; ./dev-loop.sh --stack $s --force ) > $W/deploy.$k.log 2>&1 & Q[${#Q[@]}]=$!; done
for p in "${Q[@]}"; do wait $p || { say "DEPLOY FAILED"; exit 1; }; done
arm(){ k=$1; r=$2; s=${N[$k]}; O=$W/$r/$k; mkdir -p $O/logs $O/oldlogs
  docker stop -t 240 wow-$s-worldserver >/dev/null; docker stop -t 120 wow-$s-db >/dev/null
  snap $s 'test -d /s/mysql.start && find /s/mysql -mindepth 1 -delete && cp -a --reflink=always /s/mysql.start/. /s/mysql/' || return 1
  find $A/$s/logs/worldserver -mindepth 1 -maxdepth 1 -exec mv -t $O/oldlogs {} +
  docker start wow-$s-db >/dev/null; for i in $(seq 90); do docker exec -e MYSQL_PWD=trinitycore wow-$s-db mysql -h127.0.0.1 -uroot -Ne 'select 1' >/dev/null 2>&1 && break; sleep 1; done
  docker start wow-$s-worldserver >/dev/null
  tools/observe/observe $s wait --log Server.log --grep 'ready\.\.\.|World initialized' --from boot --timeout 300 | tail -1
  docker exec wow-$s-worldserver /usr/local/bin/worldserver --version | tee $O/version.txt; }
play(){ k=$1; r=$2; s=${N[$k]}; O=$W/$r/$k; L=$A/$s/logs/worldserver
  echo "stage from $(date '+%F %T') $(uptime)" > $O/times.txt
  ./stack.sh stage $s $W/play.stage --timeout 900 > $O/stage.log 2>&1; say "$r $k stage exit $?"; tail -3 $O/stage.log
  echo "play from $(date '+%F %T') $(uptime)" >> $O/times.txt
  tools/observe/observe $s wait --for 600 | tail -1
  echo "play to $(date '+%F %T') $(uptime)" >> $O/times.txt
  docker stop -t 240 wow-$s-worldserver >/dev/null
  cp $L/bots-events.sqlite* $L/Server.log $L/Bots.log* $L/DBErrors.log $O/logs/; say "$r $k play done"; }
for r in r1 r2; do
  say "$r arm"; arm base $r & a=$!; arm cand $r & b=$!; wait $a || { say "ARM FAILED base"; exit 1; }; wait $b || { say "ARM FAILED cand"; exit 1; }
  say "$r play"; play base $r & a=$!; play cand $r & b=$!; wait $a $b
done
say readers
P1=$W/docs/evidence/i1916d-db-waits/readers/pairs.py
for r in r0 r1 r2; do echo "#### $r"; python3 -I $P1 $W/$r/base $W/$r/cand; done > $W/pairs.txt 2>&1
python3 -I $W/combined.py $W > $W/combined.txt 2>&1
python3 -I $W/events.py $W > $W/events.txt 2>&1
for k in base cand; do s=${N[$k]}; ./stack.sh hold $s "item 1916: paired plays" ; ./stack.sh down $s; done > $W/down.log 2>&1
say "ALL DONE"
