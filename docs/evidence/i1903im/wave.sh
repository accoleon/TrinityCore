#!/bin/bash
# Stages two +20 (va vb) and two +24 (wa wb) keystone parties with party run 5's stage files, one after another.
cd /home/accoleon/wowmidnight; D=stacks/active/i1903im/tree/docs/evidence/i1903ea
for s in wa va wb vb; do l=20; [ ${s:0:1} = w ] && l=24
 nice -n 10 ./stack.sh stage i1903im $D/den-key$l.stage --suffix $s 2>&1 | tail -4
 echo "$(date +%s) $s stage exit ${PIPESTATUS[0]}"
done
