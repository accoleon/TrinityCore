#!/usr/bin/env bash
# Party setup (item 1072): tank Halsey (Warrior 73), healer Korban (Discipline Priest 256), ranged Waylen
# (Frost Mage 64), melee Phillip (Assassination Rogue 259), all level 22, grouped under Halsey.
C=$(dirname "$0")/con.sh
$C "character level Halsey 22" "character level Korban 22" "character level Waylen 22" "character level Phillip 22" \
   "bots spec Halsey 73" "bots spec Korban 256" "bots spec Waylen 64" "bots spec Phillip 259" \
   "bots invite Korban Halsey" "bots invite Waylen Halsey" "bots invite Phillip Halsey"
