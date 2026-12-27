#!/bin/bash
# wave.sh SLICE STAGE-FILE KEYS SECONDS: stages the parties and holds the server until every key has cleared the second gather or lies dead
S=$1; F=$2; N=$3; SECS=$4; ROOT=/home/accoleon/wowmidnight; HERE=$(dirname "$0"); cd $ROOT
DB=$ROOT/stacks/active/$S/logs/worldserver/bots-events.sqlite
echo "$S begin $(date +%T) load $(cut -d' ' -f1-3 /proc/loadavg)"
./stack.sh stage $S $F --timeout 400 | tail -3; echo "staged $(date +%T)"
python3 -I $HERE/cleared.py $DB $N $SECS
tools/observe/observe $S console 'server info' | grep -i 'time diff'
echo "$S end $(date +%T) load $(cut -d' ' -f1-3 /proc/loadavg)"
