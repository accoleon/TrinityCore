#!/usr/bin/env bash
# Party run (task staging): finder party 1 teleported to the first Grizzled Warbringer pack (spawn 11000483); it plays its guide
# from there on to Nalorakk. Parties 2-4 keep running their own guides in their own instances.
C=$(dirname "$0")/../i1261-poly-fallback/con.sh
for b in Dntanka Dnheala Dnmagea Dnmageb Dnmagec; do $C "bots teleport $b 4777.2 -4874.2 -39 2825"; done
