#!/usr/bin/env bash
# Item 954 staging: teleport the bot onto each Webwood Spider (1986) spawn in Shadowglen in turn and let
# the spider's aggro start the fight; wait for the fight's Chaos Strike/Demon's Bite rotation casts.
# usage: fights.sh <slice> <bot> <rounds>
set -u
slice=$1 bot=$2 rounds=$3
cd /home/accoleon/wowmidnight
spawns=("10864.4 918.873 1331.67" "10849.4 961.542 1335.87" "10841.3 890.577 1333.39" "10820.9 940.297 1336.58"
        "10815.2 902.832 1336.46" "10867.1 871.102 1327.29" "10887.2 880.833 1325.75" "10898.7 898.672 1323.72"
        "10862 860.569 1327.54" "10899.5 878.412 1329.83")
for ((r = 0; r < rounds; r++)); do
  p=${spawns[$((r % ${#spawns[@]}))]}
  tools/observe/observe "$slice" console "bots teleport $bot $p 1"
  tools/observe/observe "$slice" wait --log Bots.log --grep "Bot '$bot' \[native\] rotation cast spell" --from now --timeout 30 | tail -1
  tools/observe/observe "$slice" wait --log Bots.log --grep "Bot '$bot' recuperate|Bot '$bot' rotation idle: out of combat" --from now --timeout 40 | tail -1
done
