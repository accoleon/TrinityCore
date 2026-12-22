#!/bin/bash
# Stages the wave's eight parties, run from the repository root: ta tb +20 and tc td +24 with the carry off,
# te tf +20 with the carry on (the default), tg th +24 to be put at The Hoardmonger.
set -uo pipefail
E=stacks/active/i1903it/tree/docs/evidence
stage() { # <suffix> <stage file> <carry>
    nice -n 10 ./stack.sh stage i1903it "$PWD/$E/$2" --suffix "$1" 2>&1 | tail -1
    echo "$(date +%s) $1 staged rc=${PIPESTATUS[0]}"
    [ "$3" = off ] && tools/observe/observe i1903it console "bots dungeon carry Viadok$1 off" | tail -2
}
stage ta i1903ip/den-key20.stage off
stage tc i1903ip/den-key24.stage off
stage te i1903ij/den-key20.stage on
stage tg i1903iq/den-key24.stage on
stage tb i1903ip/den-key20.stage off
stage td i1903ip/den-key24.stage off
stage tf i1903ij/den-key20.stage on
stage th i1903iq/den-key24.stage on
