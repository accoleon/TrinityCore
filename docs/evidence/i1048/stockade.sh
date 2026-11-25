#!/usr/bin/env bash
# Item 1028 regression party (P=St): a Protection Warrior tank and a Discipline Priest at level 20 (32 on the second run: the level-20 party died to the scaled adds), placed at the Stockade
# entrance (66, 2, -23) cross-map, then `bots teleport` in-map to Hogger's room (46254 at 158.0, 116.6, -35.1).
D=$(dirname "$0"); C=$D/con.sh
T=${P:-St}tank; H=${P:-St}heal
case "$1" in
  create)
    $C "bots create $T 1 1 0" "bots create $H 1 5 1" "bots mode $T staged" "bots mode $H staged" "bots login $T" "bots login $H"
    (cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --online $T,$H --timeout 120 >/dev/null) || exit 1
    $C "character level $T 20" "character level $H 20" "bots spec $T 73" "bots spec $H 256" "bots invite $H $T" ;;
  pull)
    $C "bots mode $T staged" "bots mode $H staged" "bots login $T" "bots login $H" >/dev/null
    (cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --online $T,$H --timeout 120 >/dev/null) || exit 1
    $C "revive $T" "revive $H" "bots set $T hp 100" "bots set $H hp 100" "bots set $H power 0 1000000" \
       "bots place $H 34 66 2 -23" "bots place $T 34 66 2 -23"
    (cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --for 5 >/dev/null)
    $C "bots teleport $H 140 116.6 -35.1 34" "bots teleport $T 150 116.6 -35.1 34" ;;
esac
