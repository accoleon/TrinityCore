#!/usr/bin/env bash
# Group each party under its tank (console .bots invite <bot> <leader>).
D=$(dirname "$0"); C=$D/con.sh
for P in Ka Kb Kc; do $C "bots invite ${P}heal ${P}tank" "bots invite ${P}magea ${P}tank" "bots invite ${P}mageb ${P}tank" "bots invite ${P}magec ${P}tank"; done
