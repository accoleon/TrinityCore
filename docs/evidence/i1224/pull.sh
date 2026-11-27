#!/usr/bin/env bash
# Place the party on a pack, tank first: pull.sh <x> <y> <z>   (healer/mages 1-3 yd behind the tank on x)
D=$(dirname "$0"); X=$1; Y=$2; Z=$3
$D/con.sh "revive Dntank" "revive Dnheal" "revive Dnmagea" "revive Dnmageb" "revive Dnmagec" >/dev/null
$D/con.sh "bots place Dntank 2825 $X $Y $Z" "bots place Dnheal 2825 $(awk "BEGIN{print $X-1}") $Y $Z" \
 "bots place Dnmagea 2825 $(awk "BEGIN{print $X-1.5}") $(awk "BEGIN{print $Y+2}") $Z" \
 "bots place Dnmageb 2825 $(awk "BEGIN{print $X-1.5}") $(awk "BEGIN{print $Y-2}") $Z" \
 "bots place Dnmagec 2825 $(awk "BEGIN{print $X-2}") $Y $Z" | grep -v "^>"
