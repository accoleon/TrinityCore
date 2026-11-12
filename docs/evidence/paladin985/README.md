# item 985 - Sanctification on triggered Judgment (slice-985)

Andra (Retribution, Templar, Sanctification, Divine Toll) at (-8740,323,100) facing 4.98 rad, so 5 Training Dummies are in front.
One Divine Toll cast (375576) from the client through cast-sampler:

    divine-toll-cast caster=Andra src=375576 spell=406957 target=...153292-...875 result=0   (5 lines, 4 dummies + a rat, all result=0)
    Sanctification 433671 stack add: caster Andra spell 406957 stacks 1 .. 5
    UnitPower('player',9) after the cast = 5  (spell_pal_judgment on 406957 gives Holy Power)

Before restaging (dummies behind the caster): 1 stack, Holy Power 1, four casts `result=157`
(SPELL_FAILED_UNIT_NOT_INFRONT): 406957 and 20271 both carry SpellCastingRequirements FacingCasterFlags=1, and
Spell::CheckRange (Spell.cpp:7355) enforces it on a triggered cast.

DB reads: spell_proc 432977 = `524288,128,2`; spell_script_names 406957 judgment scripts = 2; 432977 script = 1;
DBErrors.log lines for 432977/406957 = 0.

Not run: Divine Resonance pulses (the Divine Resonance node 93180, spell 386738, is not visible in the Retribution
trait tree; the visible 384027 only triggers 384028, aura 4), Hammer of Wrath (24275 has no trait node in tree 790
and is not learned by Andra; the cast sampler refuses it: no action bar slot), and the pre-fix baseline.
