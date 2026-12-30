"""Adds to World.cpp a dump of every spell and its AI data to /logs/spells.dump before "World initialized" (a comparison build, never committed)."""
p='src/server/game/World/World.cpp'; s=open(p).read()
a='    uint32 startupDuration = GetMSTimeDiffToNow(startupBegin);\n'; assert s.count(a)==1
s=s.replace(a,'''    {
        FILE* out = fopen("/logs/spells.dump", "w");
        sSpellMgr->ForEachSpellInfo([out](SpellInfo const* i)
        {
            fprintf(out, "%u %d A %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x CU %x N %lx P %x %x %u %u %u MT %u SQ %d %d C %g W %g S %g R %u T %x %x SS %u AS %u D %u %u %u %d AM %lx SM %x F %u DT %d IF %x", i->Id, int(i->Difficulty),
                i->Attributes, i->AttributesEx, i->AttributesEx2, i->AttributesEx3, i->AttributesEx4, i->AttributesEx5, i->AttributesEx6, i->AttributesEx7,
                i->AttributesEx8, i->AttributesEx9, i->AttributesEx10, i->AttributesEx11, i->AttributesEx12, i->AttributesEx13, i->AttributesEx14, i->AttributesEx15, i->AttributesEx16,
                i->AttributesCu, i->NegativeEffects.to_ulong(), uint32(i->ProcFlags[0]), uint32(i->ProcFlags[1]), i->ProcChance, i->ProcCharges, i->ProcCooldown,
                i->MaxAffectedTargets, i->SqrtDamageAndHealingDiminishing.MaxTargets, i->SqrtDamageAndHealingDiminishing.NumNonDiminishedTargets, i->ConeAngle, i->Width, i->Speed,
                i->RangeEntry ? i->RangeEntry->ID : 0, i->ExplicitTargetMask, i->RequiredExplicitTargetMask, uint32(i->GetSpellSpecific()), uint32(i->GetAuraState()),
                uint32(i->GetDiminishingReturnsGroupForSpell()), uint32(i->GetDiminishingReturnsGroupType()), uint32(i->GetDiminishingReturnsMaxLevel()), i->GetDiminishingReturnsLimitDuration(),
                i->GetAllowedMechanicMask(), i->SchoolMask, i->SpellFamilyName, i->GetDuration(), uint32(i->InterruptFlags.AsUnderlyingType()));
            for (SpellEffectInfo const& e : i->GetEffects())
                fprintf(out, " E %u %u %u %u %u %u %d %d %g %x %d", uint32(e.EffectIndex), uint32(e.Effect), uint32(e.ApplyAuraName), uint32(e.TargetA.GetTarget()), uint32(e.TargetB.GetTarget()), e.TriggerSpell,
                    e.MiscValue, e.MiscValueB, double(e.BasePoints), uint32(e.EffectAttributes.AsUnderlyingType()), e.GetImmunityInfo() ? 1 : 0);
            if (AISpellInfoType const* ai = GetAISpellInfo(i->Id, i->Difficulty))
                fprintf(out, " AI %u %u %d %d %g %u %u", uint32(ai->target), uint32(ai->condition), int(ai->cooldown.count()), int(ai->realCooldown.count()), ai->maxRange, uint32(ai->Targets), uint32(ai->Effects));
            fputc(10, out);
        });
        fclose(out);
    }

'''+a)
s=s.replace('#include "BotMgr.h"\n','#include "BotMgr.h"\n#include "CreatureAIImpl.h"\n#include "SpellInfo.h"\n',1)
open(p,'w').write(s)
