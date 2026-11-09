# usage (repo root): bash stacks/active/slice-643/tree/docs/evidence/paladin643/others.sh
# Observable 2: Avenger's Shield, Divine Toll, Hammer of Light (Divine Toll's override after Light's Guidance) and
# Shield of the Righteous through the cast sampler, with Judgments between them for Holy Power. After every cast it
# prints the boot's count of "stack add" lines and of Andra's Judgment GO lines: only a Judgment may move the first.
S=slice-643; O=tools/observe/observe
cs(){ python3 tools/client-testing/cast-sampler.py $S "$@" --char Andra | tail -1 | cut -c1-120
  echo "after $1: $($O $S logs --grep 'Sanctification 433671 stack add|spells.cast GO caster=Andra spell=275779 ' --match count | tr '\n' ' ')"; }
cs 31935 1                # Avenger's Shield
cs 375576 1               # Divine Toll -> Light's Guidance -> 1246643 (Hammer of Light ready)
cs 275779 1               # Judgment (Holy Power)
cs 427453 1               # Hammer of Light (3 Holy Power)
cs 275779 3 --gap 1.6     # Judgment x3 (Holy Power)
cs 53600 1                # Shield of the Righteous (3 Holy Power)
