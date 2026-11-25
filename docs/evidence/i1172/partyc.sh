#!/usr/bin/env bash
# Party C: all-bot finder party (the GM parties Ra/Rb are grouped, which the all-bot queue skips).
D=$(dirname "$0"); C=$D/con.sh
ALL="Rctank Rcheal Rcmagea Rcmageb Rcmagec"
$C "bots create Rctank 1 1 0" "bots create Rcheal 1 2 1" "bots create Rcmagea 1 8 0" "bots create Rcmageb 1 8 1" "bots create Rcmagec 1 8 0"
for b in $ALL; do $C "bots mode $b staged" "bots login $b"; done
cd /home/accoleon/wowmidnight && tools/observe/observe i1172 wait --online $(echo $ALL | tr ' ' ',') --timeout 120 || exit 1; cd - >/dev/null
for b in $ALL; do $C "bots goal $b none" "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe i1172 wait --for 5 >/dev/null; cd - >/dev/null
$C "bots spec Rctank 73" "bots spec Rcheal 65" "bots spec Rcmagea 64" "bots spec Rcmageb 64" "bots spec Rcmagec 64"
