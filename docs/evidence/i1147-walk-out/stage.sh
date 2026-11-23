#!/bin/bash
# Item 1147 staging, one pass: 26290 complete, the bot placed at <x y z>, staged at Westfall order 55 (step 115), plus the
# front Mercenary alive read. Appends "time PST | command | answer" to console-reads.txt beside this script.
# usage: [KEEP_POTION=1: no aura 79528 removal] stage.sh <label> <bot> <x> <y> <z>   |   stage.sh --mercs <label>   |   stage.sh --con <label> '<console line>'
cd /home/accoleon/wowmidnight || exit 1
OUT=$(dirname "$(readlink -f "$0")")/console-reads.txt
S=slice-i1147
G='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)'
con(){ local a; a=$(tools/observe/observe $S console "$1" 2>&1 | tr '\n' ' '); echo "$(TZ=America/Los_Angeles date +%H:%M:%S) | $1 | $a" | tee -a "$OUT"; }
mercs(){ local a; a=$(tools/observe/observe $S db "SELECT CONCAT('spawn ',spawnId,' respawnTime ',respawnTime,' now ',UNIX_TIMESTAMP()) FROM respawn WHERE type=0 AND mapId=0 AND spawnId IN (274301,274391,274395,274396,274401) AND respawnTime > UNIX_TIMESTAMP()" 2>&1 | tail -n +2 | tr '\n' ';');
  echo "$(TZ=America/Los_Angeles date +%H:%M:%S) | front Mercenary respawn rows (dead = row with respawnTime > now) for 274301,274391,274395,274396,274401 | ${a:-none: all alive}" | tee -a "$OUT"; }
if [ "$1" = --mercs ]; then echo "## $2" >> "$OUT"; mercs; exit 0; fi
if [ "$1" = --con ]; then echo "## $2" >> "$OUT"; con "$3"; exit 0; fi
label=$1 b=$2 x=$3 y=$4 z=$5
echo "## $label" >> "$OUT"
mercs
# The guide is staged before the quest edits: on another route the bot's AbandonUnwantedQuests sweep drops 26290 (no step
# of that route names it); staged again after them so the cursor stands on step 115 with 26290 complete.
con ".bots place $b 0 $x $y $z"; con ".bots guide stage $b 55 $G"
con ".bots quest $b remove 26290"; con ".bots quest $b add 26290"; con ".bots quest $b complete 26290"; [ -n "$KEEP_POTION" ] || con ".bots aura $b 79528 remove"
con ".bots place $b 0 $x $y $z"; con ".bots guide stage $b 55 $G"; con ".bots position $b"
