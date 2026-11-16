#!/bin/sh
# B2 staging (one kicker): the casts are aimed at Halsey; Waylen (Counterspell, range 40) stands beside it and is the only bot that
# can reach a caster (Halsey is a tank and the casters land >10 yd off); Phillip and Korban are placed ~75 yd off. .bots enemycast puts the caster 30 yd in front of the target, clipped by terrain; Drain Life reaches 20 yd,
# so when the caster lands too far (result 118 = out of range) the caster is set to 1% health (.bots enemyhp), Halsey is
# placed at another open spot of Elwynn Forest (the clip depends on where it stands and faces) and Drain Life is retried. Shadow Bolt 12739 follows 1 s after Drain Life 91291.
# usage: HP=<halsey_hp_pct> b2.sh   (HP unset: full health)
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
for b in Phillip Korban; do O ".bots place $b 0 -9520 -150 56"; done
n=0
for spot in "-9318 20 63" "-9375 -71 69.7" "-9380 -74 65" "-9397 -281 62.3" "-9412 -270 66.9" "-9368 -216 65.8" "-9314 11 64" "-9318 20 63" "-9524 -59 59.9" "-9461 49 57" "-9494 45 56.7" "-9371 52 61" "-9389 53 60.8" "-9464 80 57.7" "-9494 79 56.8" "-9418 -116 55.8" "-9460 -100 58" "-9318 20 63"; do
  n=$((n+1))
  set -- $spot "$HP"
  O ".bots place Waylen 0 $1 $2 $3" >/dev/null
  O ".bots place Halsey 0 $1 $2 $3" >/dev/null
  $OBS slice-i1033 wait --for 2 >/dev/null
  for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
  [ -n "$4" ] && O ".bots set Halsey hp $4" >/dev/null
  r=$(O ".bots enemycast Halsey 3875 91291")
  echo "try $n at $spot: $r"
  case "$r" in *"result 0 "*) break;; esac
  O ".bots enemyhp Halsey 3875 1" >/dev/null
done
O ".bots enemycast Halsey 47231 12739"
