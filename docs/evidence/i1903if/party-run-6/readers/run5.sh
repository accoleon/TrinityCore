D=../r5.sqlite; N="nice -n 19"; SFX="va vb vc vd ve vf wa wb wc wd we wf"
$N python3 ../readers/rounds.py $D 2 --gathers --pickle rounds-r5.pkl > rounds-r5.txt
$N python3 summary.py rounds-r5.pkl > summary.txt
$N python3 ../readers/clock.py $D 2 "$SFX" > clock.txt
$N python3 items.py $D 2 r5.pkl
$N python3 report.py r5.pkl rounds-r5.pkl --rows > rep-r5.txt
$N python3 ext2.py $D 2 r5ext.pkl > /dev/null
$N python3 window.py r5ext.pkl r5.pkl > window-r5.txt
$N python3 arrive.py r5ext.pkl > arrive.txt
$N python3 mech.py $D:2 > mech-r5.txt
$N python3 after_bellow.py ours $D 2 > bellow-r5.txt
$N python3 wave.py $D 2 > wave-lanes.txt
$N python3 gate.py $D 2 > gate.txt
$N python3 m2.py $D 2 > m2.txt
