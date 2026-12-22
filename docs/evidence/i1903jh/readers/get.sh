#!/bin/bash
# get.sh TAG RUN: a slim pickle of the live slice database's run
DB=/home/accoleon/wowmidnight/stacks/active/i1903jh/logs/worldserver/bots-events.sqlite
nice -n 19 python3 /tmp/i1903jh/r/ext.py /tmp/i1903jh/run$1.pkl $DB:$2 > /dev/null; ls -la /tmp/i1903jh/run$1.pkl
