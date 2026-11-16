#!/bin/sh
# Phase B re-run B2: two casts at Halsey at the same assignment pass, one kicker (Waylen, beside Halsey); Phillip and Korban placed ~75 yd off.
# FAR=<bot> places that bot ~75 yd off after the staging so the other is the only kicker; GAP=<s> waits between the two casts.
# usage: HP=<halsey hp pct> b2c.sh <entryA> <spellA> <entryB> <spellB> [yards] [gap_s]
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
Y=${5:-15}
for b in Phillip Korban; do O ".bots place $b 0 -9520 -150 56" >/dev/null; done
for spot in "-9318 20 63" "-9375 -71 69.7" "-9461 49 57" "-9494 79 56.8" "-9371 52 61"; do
  set -- $spot "$@"
  O ".bots place Waylen 0 $1 $2 $3" >/dev/null
  O ".bots place Halsey 0 $1 $2 $3" >/dev/null
  shift 3
  [ -n "$FAR" ] && O ".bots place $FAR 0 -9520 -150 56" >/dev/null
  $OBS slice-i1033 wait --for 2 >/dev/null
  for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
  [ -n "$HP" ] && O ".bots set Halsey hp $HP" >/dev/null
  O ".bots timeline Halsey" >/dev/null
  # both calls in flight together (second one DELAY seconds after the first) so the casts start within ~0.3 s
  O ".bots enemycast Halsey $1 $2 $Y" > /tmp/b2c.a &
  sleep ${DELAY:-0.1}
  O ".bots enemycast Halsey $3 $4 $Y" > /tmp/b2c.b &
  wait
  a=$(cat /tmp/b2c.a); b=$(cat /tmp/b2c.b)
  echo "A: $a"; echo "B: $b"
  case "$a$b" in *"result 0 "*"result 0 "*) break;; esac
done
