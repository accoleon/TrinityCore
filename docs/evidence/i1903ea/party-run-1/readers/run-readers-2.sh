#!/bin/bash
# readers2.sh DBDIR OUTDIR: the readers that hold their archive names in the source; they run on copies with the name replaced
P=$1; O=$2; PY=/tmp/ea1/uvpy; export WOW_ROOT=/home/accoleon/wowmidnight
for l in 20 24; do (
D=$P/r$l.sqlite; W=/tmp/ea1/w$l; rm -rf $W; mkdir -p $W/fd $W/fm $W/dy $W/fp $W/fn $W/en; X=/tmp/ea1/rd$l
run(){ n=$1; shift; { echo "\$ $*" | sed "s#$PY#python3#g;s#$P/##g"; timeout 280 "$@" 2>&1; echo "exit $?"; } > $O/$l-$n.txt; }
ln -s $D $W/fd/new.sqlite; ln -s $D $W/dy/new.sqlite; ln -s $D $W/en/new.sqlite
cd $X/i1903ds; $PY ext.py $D $W/ds.sqlite >/dev/null 2>&1; run ds-percast $PY percast.py $W/ds.sqlite 50; run ds-brew $PY brew.py $W/ds.sqlite 50
cd $X/i1903dr; run dr-rates $PY rates_by_targets.py --ref 26582959 --ours $D:50 --level $l --window run
cp $X/i1903fd/*.py $W/fd; sed -i "s#/tmp/i1903fd#$W/fd#g; s/P\['level'\]==24/P['level']==$l/; s/for s in('dd','df','dg','dn','dj')/for s in('new',)/; s/load(\['dd','df','dg','dn'\])/load(['new'])/; s/for s in('dd','df','dg')/for s in('new',)/; s/for c,n in REFS: /for c,n in []: /" $W/fd/*.py
cd $W/fd; run fd-collect $PY collect.py new; run fd-deaths $PY deaths.py new; :
for f in $X/i1903fm/readers/*.py $X/i1903fr/readers/*.py; do sed -i "s#/tmp/i1903fm#$W/fm#g" $f; done
cd $X/i1903fm/readers; run fm-extract $PY extract.py NEW $D; run fm-rule $PY rule.py NEW; run fm-brew $PY brew.py NEW; cd $X/i1903fr/readers; run fr-ratio $PY ratio.py NEW
cd $X/i1903eu; python3 - $D <<'E2'
import re,sys
s=open('pack_lib.py').read(); s=re.sub(r'ARCH = \{.*?\}', 'ARCH = {"dd5": "%s:50"}'%sys.argv[1], s, flags=re.S); open('pack_lib.py','w').write(s)
E2
export EU_CACHE=$W/eu
for f in focus target_reasons heroic holds; do run eu-$f $PY $f.py; done
cd $X/i1903fp; sed -i "s#^L.ARCH\[\"dn\"\].*##; s#/tmp/fp/dj.sqlite:8,9#$D:50#; s#/tmp/fp#$W/fp#g" *.py; export PYTHONPATH=.
for f in latency opening carry_ref; do run fp-$f $PY $f.py; done
cd $X/i1903fn; python3 - $D $W <<'E2'
import re,sys,glob
s=open('casts.py').read(); s=re.sub(r'SETS = \{.*?\)\)\}', 'SETS = {"pr": ("%s", (50,))}'%sys.argv[1], s, flags=re.S); open('casts.py','w').write(s)
for f in glob.glob('*.py'):
    s=open(f).read(); open(f,'w').write(s.replace('/tmp/fn',sys.argv[2]+'/fn'))
E2
run fn-casts $PY casts.py; run fn-table $PY table.py; run fn-causes $PY causes.py; run fn-unfired $PY unfired.py
cp $X/i1903dy/readers/*.py $W/dy; cd $W/dy; sed -i "s/(('dd','3,5'),('df','2,3'),('dn','3'))/(('new','50'),)/; s/('dd','df','dn')/('new',)/" *.py; [ $l = 20 ] && sed -i "s/'level')==24/'level')==20/; s/\['level'\]==24/['level']==20/; s/\"level\":24/\"level\":20/" *.py
run dy-ours $PY ours2.py; run dy-rules $PY rules.py; run dy-misses $PY misses.py; run dy-stack $PY stack.py
cd $W/en; run en-party $PY $X/i1903en/readers/party.py new
cd $X/i1903fj; run fj-heal $PY heal_model.py /tmp/ea1/ours$l.pkl
) & done; wait
for f in $(grep -L '^exit 0' $O/*.txt | grep -v jobs); do echo "## $(basename $f): $(tail -n 2 $f | head -1 | cut -c1-170)"; done
