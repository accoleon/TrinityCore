#!/bin/bash
# trim.sh <file>: list the #include lines whose single removal still compiles
f=$1
grep -n '^#include' $f | grep -v "Internal.h" | grep -v '"BotQuestMgr.h"\|"BotRotationMgr.h"' | cut -d: -f1 | xargs -P 22 -I{} /build/i1206/trim1.sh $f {} | sort -n
