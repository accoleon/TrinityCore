#!/usr/bin/env bash
# `.bots knows` of the hero-tree markers for each healer: Eternal Flame 156322 (Herald of the Sun), Holy Armaments
# talent 1289728 and Holy Bulwark 432459 (Lightsmith), Divine Toll 375576, Word of Glory 85673; then `.bots talents list`.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for h in $HEALS; do
  for s in 156322 1289728 432459 375576 85673; do $C "bots knows $h $s" | tail -1; done
  $C "bots talents $h list" | grep -v "^>"
done
