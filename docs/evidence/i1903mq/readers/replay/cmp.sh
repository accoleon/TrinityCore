#!/bin/bash
# cmp.sh BIN: the replay of the three archives
for a in mj ky kp; do echo $a; docker run --rm -i -v $PWD:/w:ro trinitycore/circle-ci:debian-13-builder-mold /w/$1 < $a.tsv; done
