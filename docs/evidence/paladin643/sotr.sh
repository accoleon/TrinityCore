# usage (repo root): bash stacks/active/slice-643/tree/docs/evidence/paladin643/sotr.sh
# Observable 2, second part (others.sh's last Judgment found no charge and SotR then lacked Holy Power; Holy Power
# decays out of combat): Blessed Hammer x2 and one Judgment for Holy Power, then Shield of the Righteous; counts as in others.sh.
S=slice-643; O=tools/observe/observe
cs(){ python3 tools/client-testing/cast-sampler.py $S "$@" --char Andra | tail -1 | cut -c1-120
  echo "after $1: $($O $S logs --grep 'Sanctification 433671 stack add|spells.cast GO caster=Andra spell=275779 ' --match count | tr '\n' ' ')"; }
cs 204019 2 --gap 1.6     # Blessed Hammer x2 (Holy Power)
cs 275779 1               # Judgment (Holy Power)
cs 53600 1                # Shield of the Righteous
