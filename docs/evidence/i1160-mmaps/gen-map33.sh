#!/usr/bin/env bash
# Item 1160: build map 33's navmesh with the slice tree's mmaps_generator (bin/Release/bin of the slice build),
# data/ read-only as input, into <out>/mmaps. gen-map33.sh <slice build dir> <out dir> [generator args...]
set -euo pipefail
build=$(realpath "$1"); out=$(realpath -m "$2"); shift 2
mkdir -p "$out"
docker run --rm --user "$(id -u):$(id -g)" -e LD_LIBRARY_PATH=/build/bin/Release/lib $(env | grep -o "^MM33_[A-Z]*=[^ ]*" | sed "s/^/-e /" | tr "\n" " ") \
    -v "$build":/build:ro -v /home/accoleon/wowmidnight/data:/data:ro -v "$out":/out \
    --entrypoint /build/bin/Release/bin/mmaps_generator trinitycore/circle-ci:debian-13-builder-mold \
    --input /data --output /out --silent "$@" 33
