#!/bin/bash
# run.sh OUT PLANNER_DIR SOURCES...
T=/home/accoleon/wowmidnight-runtime/stacks/active/i1903mq/tree
docker run --rm -u 1000:1000 --cpus 6 -v $T:/src:ro -v $PWD:/w -w /w trinitycore/circle-ci:debian-13-builder-mold bash cc.sh "$@" > err.txt 2>&1; rg "error|undefined" err.txt | head -20
