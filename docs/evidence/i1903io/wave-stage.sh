#!/bin/bash
# Stages six +24 keystone parties (ka to kf) one after another with the reference party's stage file.
cd /home/accoleon/wowmidnight; D=stacks/active/i1903io/tree/docs/evidence/i1903ea
for s in ka kb kc kd ke kf; do
 nice -n 10 ./stack.sh stage i1903io $D/den-key24.stage --suffix $s 2>&1 | tail -3
 echo "$(date +%s) $s stage exit ${PIPESTATUS[0]}"
done
