# usage (repo root): bash stacks/active/slice-643/tree/docs/evidence/paladin643/window.sh
# Observable 1: three Judgments ~4 s apart through the cast sampler (Andra targets the Dungeoneer's Training Dummy,
# Judgment 275779 on bar slot 7), then a server-side read of 433671 right after the third (saveall + character_aura,
# the client hides auras in combat), then wait for the last stack to expire and print the Sanctification lines.
S=slice-643; O=tools/observe/observe
python3 tools/client-testing/cast-sampler.py $S 275779 3 --char Andra --gap 4 || exit 1
$O $S console saveall >/dev/null
$O $S db "SELECT spell, stackCount, remainTime, maxDuration FROM character_aura WHERE guid=4 AND spell=433671"
$O $S wait --log Server.log --grep "Sanctification 433671 stack expire: caster Andra stacks 0" --from boot --timeout 60 >/dev/null || exit 1
$O $S logs --grep "Sanctification 433671|spells.cast GO caster=Andra spell=275779" --match tail --lines 20
