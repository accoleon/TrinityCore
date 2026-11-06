#!/usr/bin/env bash
# Item 940 staging (the brief's ## Staging): a fresh Worgen (race 22) bot, mode staged, on the Alliance Worgen
# Starter guide, levelled, the quest added and the guide row staged.
#   stage.sh <slice> <bot> <class> <level> <questId> <step_order> [reward=<q,...>] [place=<x,y,z>]
#   druid:   stage.sh slice-i940 Pgdruid 11 6 14222 44
#   warrior: stage.sh slice-i940 Pgwarr 1 8 14382 62 reward=14375 place=-2016.56,2614.11,-2
# reward=14375: the ship crowd (Forsaken Footsoldier 36810, phase 181) is shown by spell_area 68481 in zone 4714
#   from 14375 rewarded (quest_start_status 64); without it the warrior's ship holds only Captain Anson.
# place=: the catapult row's guide point on map 654; a fresh bot's walk from the Gilneas start area to it stops with
#   `route stop: hop_failed ... made no progress for 45 s (894 yd left)`. The bot is placed online, then staged.
set -euo pipefail
slice=$1 bot=$2 class=$3 level=$4 quest=$5 order=$6; shift 6
reward="" place=""
for a in "$@"; do case $a in reward=*) reward=${a#reward=};; place=*) place=${a#place=};; esac; done
root=${WOW_ROOT:-$HOME/wowmidnight}
c() { echo "> $1"; "$root/tools/observe/observe" "$slice" console "$1" | tail -2; }
c ".bots create $bot 22 $class"
c ".bots mode $bot staged"
c ".bots login $bot"
for _ in $(seq 1 12); do
    "$root/tools/observe/observe" "$slice" console ".bots list" | grep -q "| $bot " && break
    "$root/tools/observe/observe" "$slice" wait --log Bots.log --from now --grep "Bot '$bot'" --timeout 10 >/dev/null || true
done
c ".character level $bot $level"
c ".bots goal $bot questing"
for q in ${reward//,/ }; do c ".bots quest $bot reward $q"; done
c ".bots quest $bot add $quest"
[ -n "$place" ] && c ".bots place $bot 654 ${place//,/ }"
c ".bots guide stage $bot $order Leveling Guides\\Starter Guides\\Worgen Starter"
c ".bots position $bot"
date -u +"staged at %FT%TZ"
