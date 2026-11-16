#!/usr/bin/env bash
# Item 1024 staging (item 954's spawn list): teleport the bot onto each Webwood Spider (1986) spawn in
# Shadowglen in turn; the spider's aggro starts the fight. The rotation lines are events in
# bots-events.sqlite in this build (not Bots.log), so each round waits a fixed time.
# usage: fights.sh <slice> <bot> <first-round> <last-round>
set -u
slice=$1 bot=$2 from=$3 to=$4
cd /home/accoleon/wowmidnight
spawns=("10864.4 918.873 1331.67" "10849.4 961.542 1335.87" "10841.3 890.577 1333.39" "10820.9 940.297 1336.58"
        "10815.2 902.832 1336.46" "10867.1 871.102 1327.29" "10887.2 880.833 1325.75" "10898.7 898.672 1323.72"
        "10862 860.569 1327.54" "10899.5 878.412 1329.83")
for ((r = from; r < to; r++)); do
  p=${spawns[$((r % ${#spawns[@]}))]}
  tools/observe/observe "$slice" console "bots teleport $bot $p 1" | head -1
  tools/observe/observe "$slice" wait --for 40 | tail -1
done
