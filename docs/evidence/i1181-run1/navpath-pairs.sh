#!/usr/bin/env bash
# Item 1181: the door pairs, each a teleport of the probe bot to the near-side start and one .bots navpath to the far-side target.
# usage: navpath-pairs.sh <slice> <bot>   (from the repo root); prints the console replies.
set -u
S=${1:?slice}; B=${2:?bot}
P() { tools/observe/observe "$S" console "$1"; }
pair() { # label  start(x y z)  target(x y z)
  echo "=== $1"; P "bots teleport $B $2 33" ; P "bots navpath $B $3 65535 8192 24"; }
pair "224816 Cell Door: corridor -> cell"              "-247.9 2135.9 81.1"  "-240.4 2132.9 81.1"
pair "224812 Cell Door: corridor -> cell"              "-247.9 2135.9 81.1"  "-244.0 2122.7 81.1"
pair "224811 Cell Door: corridor -> cell"              "-247.9 2135.9 81.1"  "-247.5 2114.9 81.2"
pair "224824 Courtyard Door: hall -> courtyard"        "-239.7 2156.1 90.6"  "-238.0 2172.0 90.6"
pair "224824 Courtyard Door: courtyard -> hall"        "-238.0 2172.0 86.8"  "-239.7 2150.0 90.6"
pair "224824+224816: courtyard -> cell"                "-238.0 2172.0 86.8"  "-240.4 2132.9 81.1"
pair "224824+224811: courtyard -> cell"                "-238.0 2172.0 86.8"  "-247.5 2114.9 81.2"
pair "224839 Sorcerer's Gate: Walden floor -> far"     "-133.7 2168.0 129.2" "-124.4 2164.3 129.2"
pair "224839 Sorcerer's Gate: far -> Walden floor"     "-124.4 2164.3 129.2" "-133.7 2168.0 129.2"
pair "224839+224840: Walden floor -> Arugal's Lair"   "-133.7 2168.0 129.2" "-114.4 2160.4 155.7"
pair "224840 Arugal's Lair: stair top -> lair"         "-121.8 2163.4 155.7" "-114.4 2160.4 155.7"
