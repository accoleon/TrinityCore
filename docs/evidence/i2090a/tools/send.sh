#!/bin/bash
# send.sh <label> <skip list>: resend the pet spells in the running session, then ping; prints OK or FROZE
cd /home/accoleon/wowmidnight; W=stacks/active/i2090a/logs/worldserver; case "$2" in tail*) ;; *) echo "$2" > $W/petskip;; esac; touch $W/petsend
tools/observe/observe i2090a wait --for 4 >/dev/null
if tools/observe/observe i2090a wth get Frza ping --timeout 10 >/dev/null; then r=OK; else r=FROZE; fi
echo "$(date -u +%H:%M:%SZ) resend $1 skip=[$2] left=$(ls $W/petsend 2>/dev/null) $r" | tee -a /home/accoleon/wowmidnight-runtime/evidence/i2090a/logins.txt
