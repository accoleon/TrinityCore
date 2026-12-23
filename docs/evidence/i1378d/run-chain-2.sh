#!/bin/bash
cd /home/accoleon/wowmidnight || exit 1
o() { tools/observe/observe i1378d console "$1" 2>&1; }
B="Preyar Preymag Preyhun"
tp() { for b in $B; do o ".bots teleport $b $1 0" >/dev/null; done; sleep 4; }
probe() { for b in $B; do o ".preyprobe $b $1 $2 $3"; done; }
echo "## after the fight"; probe status 93043 253513
tp "9522 -3886 57.18"
probe turnin 93043 253513
echo "## 93086"; probe accept 93086 253513
echo "## 92177 refused before 93086 is rewarded (at 246231)"; tp "8555 -4923 44.73"; probe accept 92177 246231
probe turnin 93086 246231
echo "## 92177"; probe accept 92177 246231
