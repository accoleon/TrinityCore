#!/bin/bash
# accept.sh <char> <n> <test file>...: one login, then the recorded tests; appends each exit status to acceptance.txt
cd /home/accoleon/wowmidnight; D=stacks/active/i2090b/tree/docs/evidence/i2090b; c=$1; n=$2; shift 2
bash $D/tools/login.sh $c final-$n
for t in "$@"; do ./client.sh i2090b run-test $PWD/$D/$t > /tmp/i2090b-$c-$n-$t.txt 2>&1; x=$?
 grep "^FAIL\|expect failed" /tmp/i2090b-$c-$n-$t.txt
 e=$(grep '^evidence:' /tmp/i2090b-$c-$n-$t.txt | awk '{print $2}'); cp $e $D/$c-$n-$t.wth.txt
 echo "$(date -u +%H:%M:%SZ) $c login $n $t exit $x $(basename $e)" | tee -a $D/acceptance.txt; done
