#!/usr/bin/env bash
# Each party inside its own Den of Nalorakk instance (map 2825): the tank at (4435.3,-5501.8,99.33), the healer and
# two mages at the blind spots of the earlier run, the third mage at a spot that saw the tank.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for p in a b c; do
  $C "bots teleport ${P}${p}tank 4435.3 -5501.8 99.33 2825" \
     "bots teleport ${P}${p}heal 4429.88 -5503.13 98.21 2825" \
     "bots teleport ${P}${p}mageb 4428.04 -5503.50 98.15 2825" \
     "bots teleport ${P}${p}magec 4428.89 -5504.88 98.20 2825" \
     "bots teleport ${P}${p}magea 4426.76 -5502.21 98.11 2825"
done
