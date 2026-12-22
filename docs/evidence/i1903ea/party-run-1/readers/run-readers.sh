#!/bin/bash
# readers.sh DBDIR OUTDIR: every reader of the plan, once per key level (rd20/rd24 are the evidence dirs, rd20 with level 24 -> 20)
P=$1; O=$2; mkdir -p $O; export WOW_ROOT=/home/accoleon/wowmidnight
UV=/tmp/ea1/uvpy
job(){ # level name dir cmd...
 l=$1 n=$2 d=$3; shift 3; ( cd /tmp/ea1/rd$l/$d && { echo "\$ (cd docs/evidence/$d; $*)" | sed "s#$UV#python3#; s#$P/##g"; EU_CACHE=/tmp/ea1/eu$l PYTHONPATH=. timeout 280 "$@" 2>&1; echo "exit $?"; } > $O/$l-$n.txt ); }
export -f job; export P O UV
for l in 20 24; do D=$P/r$l.sqlite; R=50; cat <<X
job $l eg-split i1903eg $UV split.py $D $R
job $l dp-fight i1903dp $UV fight-check.py $D
job $l ej-rates i1903ej $UV rates.py $D:$R
job $l cz-capacity i1903cz $UV capacity2.py $D $R
job $l dd-segments i1903dd $UV segments.py $D $R
job $l dq-danger i1903dq $UV danger.py $D:$R
job $l dq-deathpicks i1903dq $UV deathpicks.py $D:$R
job $l dq-healsplit i1903dq $UV healsplit.py $D:$R
job $l du-atboss i1903du $UV after_atboss.py $D $R
job $l du-mitig i1903du $UV our_mitigation.py $D $R
job $l du-coverage i1903du $UV survival_by_coverage.py $D:$R
job $l dj-defs i1903dj $UV defs.py $D $R
job $l ds-percast i1903ds $UV percast.py $D $R
job $l ds-brew i1903ds $UV brew.py $D $R
job $l dr-rates i1903dr $UV rates_by_targets.py $D:$R
job $l eb-vessel i1903eb $UV vessel_ours.py $D
job $l eb-hit i1903eb $UV ours_hit.py $D $R
job $l er-ours i1903er $UV ours.py $D
job $l er-bladestorm i1903er $UV bladestorm-share.py $D
job $l ek-brew i1903ek $UV phase.py brew $D:$R
job $l ek-bladestorm i1903ek $UV bladestorm.py $D
job $l ek-rolling i1903ek $UV rolling.py $D:$R
job $l ek-perhit i1903ek $UV perhit.py feral $D:$R
job $l ek-boss i1903ek $UV boss.py one hoard $l $D:$R
job $l em-check i1903em $UV readers/check.py $D
job $l eo-rest i1903eo $UV ours_rest.py $D $R --level $l
job $l ev-throws i1903ev $UV throws_ours.py $D:$R
job $l ev-deaths i1903ev $UV deaths.py $D:$R --first
job $l ev-bellow i1903ev $UV replay_bellow.py $D:$R
job $l ev-abilities i1903ev $UV ours_abilities.py $D:$R
job $l ex-clock i1903ex $UV clock.py ours $D $R
job $l ex-after12 i1903ex $UV after12.py $D $R
job $l ez-energy i1903ez $UV energy.py budget $D
job $l ez-clearcasting i1903ez $UV clearcasting.py $D
job $l fc-soaks i1903fc $UV ours_soaks.py $D:$R
job $l fc-knock i1903fc $UV knockback.py $D:$R
job $l fc-pile i1903fc $UV pile_margin.py $D:$R
job $l fg-amb i1903fg $UV amb.py $D
job $l fg-effect i1903fg $UV effect.py $D $R
job $l fg-cc2 i1903fg $UV cc2.py $D
job $l fh-swings i1903fh $UV ours_swings.py $D
job $l fk-ours i1903fk $UV ours.py $D:$R
job $l fl-clock i1903fl $UV after_clock.py ours $D $R --level $l
job $l 18e-recov i1918e $UV recoveries.py $D
job $l ft-deaths i1903ft $UV deaths.py $D:$R
job $l fj-healing i1903fj $UV ours_healing.py $D:$R /tmp/ea1/ours$l.pkl
job $l 18d-cross i1918d sqlite3 -readonly $D ".read crossing.sql"
X
done > $O/jobs.txt
xargs -P 6 -d '\n' -I{} bash -c '{}' < $O/jobs.txt
grep -L '^exit 0' $O/*.txt | xargs -n1 basename | tr '\n' ' '
