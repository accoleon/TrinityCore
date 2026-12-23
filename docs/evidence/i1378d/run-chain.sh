#!/bin/bash
# The unlock chain on slice i1378d, three bots side by side. `.preyprobe` was a temporary command of this run's build:
# it sends CMSG_QUEST_GIVER_ACCEPT_QUEST / _CHOOSE_REWARD for the bot at the real NPC, so the core's own gates apply.
cd /home/accoleon/wowmidnight || exit 1
o() { tools/observe/observe i1378d console "$1" 2>&1; }
B="Preyar Preymag Preyhun"
tp() { for b in $B; do o ".bots teleport $b $1 0" >/dev/null; done; sleep 4; }
probe() { for b in $B; do o ".preyprobe $b $1 $2 $3"; done; }
open() { for b in $B; do o ".bots open $b $1"; done; sleep 4; }

echo "## refused before 95114 is rewarded (at 246231)"; tp "8555 -4923 44.73"; probe accept 92926 246231
echo "## 95114"; tp "8442 -4672 38.94"; probe accept 95114 259865
tp "8555 -4923 44.73"; probe turnin 95114 246231
echo "## 92926"; probe accept 92926 246231
tp "9522 -3886 57.18"
echo "## 92945 refused before 92926 is rewarded"; probe accept 92945 253513
probe turnin 92926 253513
echo "## 93043 refused before 92945 is rewarded"; probe accept 93043 253513
echo "## 92945"; probe accept 92945 253513
tp "9508 -3893 57.07"; open 602732; probe status 92945 253513
tp "9506 -3896.5 57.06"; open 587078; sleep 3; probe status 92945 253513
tp "9509 -3896.5 57.06"; open 584755; sleep 3; probe status 92945 253513
tp "9511 -3896 57.06"; open 584775; sleep 8; probe status 92945 253513
tp "9517 -3896 57.06"; open 584756; sleep 3; probe status 92945 253513
tp "9522 -3886 57.18"
echo "## 93086 refused before 93043 is rewarded"; probe turnin 92945 253513; probe accept 93086 253513
echo "## 93043"; probe accept 93043 253513
tp "9513 -3894.5 57.06"; open 584776; probe status 93043 253513
