# usage (repo root): bash stacks/active/slice-643/tree/docs/evidence/paladin643/cap.sh [gap]
# Observable 4: with `.cheat cooldown on` / `.cheat casttime on` on Andra (no server GCD, the Judgment charge restored
# after each cast), 21 Judgments as fast as the client accepts them (its own ~1 s global cooldown drops a press sent
# sooner; a 0.05, 0.25 and 0.8 s gap each lost cast 2), then a server-side read of 433671, the highest stack count the
# run's "stack add" lines reached, and the boot's counts. The stack count must never exceed 20.
S=slice-643; O=tools/observe/observe; G=${1:-0.8}
before=$($O $S logs --grep 'Sanctification 433671 stack add' --match count | cut -f1)
python3 tools/client-testing/cast-sampler.py $S 275779 21 --char Andra --gap $G | tail -2 | cut -c1-200
$O $S console saveall >/dev/null
$O $S db "SELECT spell, stackCount, remainTime, maxDuration FROM character_aura WHERE guid=4 AND spell=433671"
$O $S logs --grep 'Sanctification 433671 stack (add|expire)' --match tail --lines 200 > /tmp/p643-cap-lines.txt
after=$($O $S logs --grep 'Sanctification 433671 stack add' --match count | cut -f1)
echo "stack add lines this run: $((after-before)); highest stacks in them: $(grep 'stack add' /tmp/p643-cap-lines.txt | tail -n $((after-before)) | awk '{print $NF}' | sort -n | tail -1)"
$O $S logs --grep 'stack add: caster Andra spell 275779 stacks (2[1-9]|[3-9][0-9])$|stack replaced at cap|spells.cast GO caster=Andra spell=275779 ' --match count
