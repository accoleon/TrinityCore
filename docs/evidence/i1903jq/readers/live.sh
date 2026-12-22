#!/bin/bash
# live.sh RUNID NAME [SUFFIXES] - a pickle of the running slice database, read in place (a backup starts over at each write)
W=/home/accoleon/wowmidnight-runtime/evidence/i1903jq/work
cd "$(dirname "$0")"; nice -n 19 python3 ext.py $W/$2.pkl /home/accoleon/wowmidnight/stacks/active/i1903jq/logs/worldserver/bots-events.sqlite:$1${3:+:$3}
