#!/bin/bash
# split.sh FULL DIR: DIR/r20.sqlite and DIR/r24.sqlite, run 50 with the bots of one key level each
for l in 20 24; do s=t; [ $l = 24 ] && s=u; o=$2/r$l.sqlite; cp --reflink=auto $1 $o
sqlite3 $o "pragma journal_mode=off; create temp table k as select guid from bot where name glob '*${s}[a-f]' and (name glob 'Viadok*' or name glob 'Kukok*' or name glob 'Tuflash*' or name glob 'Tretrar*' or name glob 'Saedrag*'); delete from event where run_id<>50 or (guid is not null and guid not in (select guid from k)); vacuum; analyze;" & done; wait; ls -la $2/r2?.sqlite
