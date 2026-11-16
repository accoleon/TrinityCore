/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CombatAI.h"
#include "Containers.h"
#include "CreatureAIImpl.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "PhasingHandler.h"
#include "WaypointDefines.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "SharedDefines.h"
#include "TemporarySummon.h"
#include <array>

namespace Scripts::EasternKingdoms::Westfall
{
namespace Creatures
{
    static constexpr uint32 EnergizedHarvestReaper = 42342;
    static constexpr uint32 OverloadedHarvestGolem = 42601;
    static constexpr uint32 JangolodeMineGlubtok = 42492;
    static constexpr uint32 JangolodeMineFigure = 42515;
    static constexpr uint32 HomelessStormwindCitizen1 = 42386;
    static constexpr uint32 HomelessStormwindCitizen2 = 42384;
    static constexpr uint32 WestPlainDrifter = 42391;
    static constexpr uint32 Transient = 42383;
    static constexpr uint32 LousPartingThoughtsTrigger = 42562;
    static constexpr uint32 Thug = 42387;
    static constexpr uint32 SmallTimeHustler = 42390;
}

namespace Quests
{
    static constexpr uint32 MurderWasTheCaseThatTheyGaveMe = 26209;
    static constexpr uint32 LousPartingThoughts = 26232;
}

namespace AreaTriggers
{
    static constexpr uint32 TwoShoedLouThugs = 5988;
    static constexpr uint32 MortwakesTowerTop = 5994;
}

namespace Spells
{
    static constexpr uint32 JangolodeMineSummonFigure = 79265;
    static constexpr uint32 JangolodeMineSummonGlubtok = 79263;
    static constexpr uint32 HoboInformation1 = 79181;
    static constexpr uint32 HoboInformation2 = 79182;
    static constexpr uint32 HoboInformation3 = 79183;
    static constexpr uint32 HoboInformation4 = 79184;
    static constexpr uint32 SummonRagamuffinLooter = 79169;
    static constexpr uint32 SummonRagamuffinLooter1 = 79170;
    static constexpr uint32 SummonRagamuffinLooter2 = 79171;
    static constexpr uint32 SummonRagamuffinLooter3 = 79172;
    static constexpr uint32 SummonRagamuffinLooter4 = 79173;
    static constexpr uint32 HoboAggro = 79168;
    static constexpr uint32 HoboInformation = 79184;
}

namespace Gossip
{
    namespace GossipOption
    {
        static constexpr uint32 GossipOption0 = 0;
        static constexpr uint32 GossipOption1 = 1;
    }
}

namespace Events
{
    namespace ItsAlive
    {
        static constexpr uint32 CheckArea = 1;
        static constexpr uint32 DespawnHarvester = 2;
    }

    namespace MurderWasTheCaseThatTheyGaveMe
    {
        static constexpr uint32 HoboTalk = 1;
        static constexpr uint32 JackpotIntro = 2;
        static constexpr uint32 HoboCry = 3;
        static constexpr uint32 PropertyRage = 4;
        static constexpr uint32 JackpotMiddle = 5;
        static constexpr uint32 JackpotEnd = 6;
        static constexpr uint32 ResumeMove = 7;
        static constexpr uint32 GroupOOC = 1;
    }

    namespace LousPartingThoughts
    {
        static constexpr uint32 SummonThugs = 1;
        static constexpr uint32 ThugSay0 = 2;
        static constexpr uint32 ThugSay1 = 3;
        static constexpr uint32 ThugSay2 = 4;
        static constexpr uint32 ThugSay3 = 5;
        static constexpr uint32 ThugSay4 = 6;
        static constexpr uint32 ThugSay5 = 7;
        static constexpr uint32 ThugSay6 = 8;
        static constexpr uint32 ThugCredit = 9;
        static constexpr uint32 ThugShoot1 = 10;
        static constexpr uint32 ThugShoot2 = 11;
        static constexpr uint32 ThugScream = 12;
        static constexpr uint32 ThugWarning = 13;
        static constexpr uint32 HustlerSay0 = 14;
        static constexpr uint32 HustlerSay1 = 15;
        static constexpr uint32 HustlerEventReset = 16;
    }
}

namespace Actions
{
    namespace MurderWasTheCaseThatTheyGaveMe
    {
        static constexpr uint32 HoboAggroAction = 1;
        static constexpr uint32 HoboAggroActionDone = 2;
    }
    namespace LousPartingThoughts
    {
        static constexpr uint32 ThugReset = 1;
    }
}

namespace Data
{
    static constexpr uint32 DataThugDeath = 1;
}

namespace Text
{
    namespace HarvestGolem
    {
        static constexpr uint32 AnnounceOutOfArea = 0;
    }
    namespace HoboText
    {
        static constexpr uint32 HoboSayClue1 = 0;
        static constexpr uint32 HoboSayClue2 = 1;
        static constexpr uint32 HoboSayClue3 = 2;
        static constexpr uint32 HoboSayClue4 = 3;
        static constexpr uint32 HoboAggroBribe = 4;
        static constexpr uint32 HoboAggroConvince = 5;
        static constexpr uint32 HoboEvent = 6;
        static constexpr uint32 HoboJackpotIntro = 7;
        static constexpr uint32 HoboJackpotEnd = 8;
        static constexpr uint32 HoboPropertyRage = 9;
        static constexpr uint32 HoboFlee = 10;
    }
    namespace ThugText
    {
        static constexpr uint32 ThugSay0 = 0;
        static constexpr uint32 ThugSay1 = 1;
        static constexpr uint32 ThugSay2 = 2;
        static constexpr uint32 ThugSay3 = 3;
        static constexpr uint32 ThugSay4 = 4;
        static constexpr uint32 ThugSay5 = 5;
        static constexpr uint32 ThugSay6 = 6;
        static constexpr uint32 SayWarning = 0;
    }
    namespace SmallTimeHustlerText
    {
        static constexpr uint32 HustlerSay0 = 0;
        static constexpr uint32 HustlerSay1 = 1;
    }
}

namespace Sounds
{
    static constexpr uint32 Shooting = 15071;
    static constexpr uint32 Scream = 17852;
}

namespace Area
{
    static constexpr uint32 TheMoestFarm = 918;
}

// 79084 - Unbound Energy
class spell_westfall_unbound_energy : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) -> bool
        {
            return caster->ToWorldObject() == target;
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_westfall_unbound_energy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 42601 - Overloaded Harvest Golem
struct npc_westfall_overloaded_harvest_golem : public ScriptedAI
{
    npc_westfall_overloaded_harvest_golem(Creature* creature) : ScriptedAI(creature) {}

    void JustAppeared() override
    {
        _events.ScheduleEvent(Events::ItsAlive::CheckArea, 1s);
    }

    void PassengerBoarded(Unit* /*passenger*/, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case Events::ItsAlive::CheckArea:
                    if (me->GetAreaId() != Area::TheMoestFarm)
                    {
                        if (Unit* owner = me->GetCharmerOrOwner())
                            Talk(Text::HarvestGolem::AnnounceOutOfArea, owner);
                        _events.ScheduleEvent(Events::ItsAlive::DespawnHarvester, 8s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                case Events::ItsAlive::DespawnHarvester:
                    if (me->GetAreaId() != Area::TheMoestFarm)
                        me->DespawnOrUnsummon();
                    else
                        _events.ScheduleEvent(Events::ItsAlive::CheckArea, 1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 79425 - Reaping Blows
class spell_westfall_reaping_blows : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }) && ValidateSpellInfo({ uint32(spellInfo->GetEffect(EFFECT_1).TriggerSpell) });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // HACK
        // periodic ticks are forcing to cast the spell onto himself instead of target
        // ref AuraEffect::HandlePeriodicTriggerSpellAuraTick
        PreventDefaultAction();
        if (Creature* reaper = GetTarget()->FindNearestCreature(Creatures::EnergizedHarvestReaper, 5.f, true))
            GetTarget()->CastSpell(reaper, GetSpellInfo()->GetEffect(EFFECT_1).TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_westfall_reaping_blows::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 79436 - Wake Harvest Golem
class spell_westfall_wake_harvest_golem : public SpellScript
{
    SpellCastResult CheckTarget()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || !target->IsCreature())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsPlayer())
            return;

        if (Creature* target = GetHitCreature())
        {
            caster->ToPlayer()->KilledMonsterCredit(Creatures::OverloadedHarvestGolem);
            target->DespawnOrUnsummon(100ms);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_westfall_wake_harvest_golem::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_westfall_wake_harvest_golem::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79262 - Summon Lou's House
class spell_westfall_summon_lous_house : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(nullptr, Spells::JangolodeMineSummonFigure, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        caster->CastSpell(nullptr, Spells::JangolodeMineSummonGlubtok, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_westfall_summon_lous_house::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79275 - Quest Credit: Jangolde Event
class spell_westfall_quest_credit_jangolode_event : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->ExitVehicle();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_westfall_quest_credit_jangolode_event::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79290 - General Trigger 1: Glubtok
// 79292 - General Trigger 2: Glubtok
// 79294 - General Trigger 3: Glubtok
// 79297 - General Trigger 4: Glubtok
class spell_westfall_livin_the_life_ping_glubtok : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Player* player = Object::ToPlayer(GetCaster());
        if (!player)
            return;

        targets.clear();
        if (Creature* creature = player->FindNearestCreatureWithOptions(50.0f, { .CreatureId = Creatures::JangolodeMineGlubtok, .OwnerGuid = player->GetGUID() }))
            targets.push_back(creature);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_westfall_livin_the_life_ping_glubtok::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 79279 - General Trigger 1: Figure
// 79283 - General Trigger 2: Figure
// 79284 - General Trigger 3: Figure
// 79287 - General Trigger 4: Figure
class spell_westfall_livin_the_life_ping_figure : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Player* player = Object::ToPlayer(GetCaster());
        if (!player)
            return;

        targets.clear();
        if (Creature* creature = player->FindNearestCreatureWithOptions(50.0f, { .CreatureId = Creatures::JangolodeMineFigure, .OwnerGuid = player->GetGUID() }))
            targets.push_back(creature);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_westfall_livin_the_life_ping_figure::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 79273 - Despawn Jangolode Actor
class spell_westfall_despawn_jangolode_actor : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Player* player = Object::ToPlayer(GetCaster());
        if (!player)
            return;

        targets.clear();
        if (Creature* creature = player->FindNearestCreatureWithOptions(50.0f, { .CreatureId = Creatures::JangolodeMineGlubtok, .OwnerGuid = player->GetGUID() }))
            targets.push_back(creature);

        if (Creature* creature = player->FindNearestCreatureWithOptions(50.0f, { .CreatureId = Creatures::JangolodeMineFigure, .OwnerGuid = player->GetGUID() }))
            targets.push_back(creature);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_westfall_despawn_jangolode_actor::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 42386 - Homeless Stormwind Citizen
// 42384 - Homeless Stormwind Citizen
// 42384 - West Plain Drifter
// 42383 - Transient
struct npc_westfall_hobo_witness : public ScriptedAI
{
    npc_westfall_hobo_witness(Creature* creature) : ScriptedAI(creature), _bribeFailed(false), _hoboRage(false), _flee(false) {}

    struct HoboClueData
    {
        uint32 SpellID;
        uint32 TextID;
    };

    static constexpr std::array<HoboClueData, 4> HoboClues =
    { {
        { Spells::HoboInformation1, Text::HoboText::HoboSayClue1 },
        { Spells::HoboInformation2, Text::HoboText::HoboSayClue2 },
        { Spells::HoboInformation3, Text::HoboText::HoboSayClue3 },
        { Spells::HoboInformation4, Text::HoboText::HoboSayClue4 },
    } };

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint8 clueGainChance = 0;
        switch (gossipListId)
        {
            case Gossip::GossipOption::GossipOption0:
            {
                clueGainChance = 25;
                break;
            }
            case Gossip::GossipOption::GossipOption1:
            {
                clueGainChance = 75;
                _bribeFailed = true;
                break;
            }
            default:
                return true;
        }

        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        CloseGossipMenuFor(player);
        if (roll_chance(clueGainChance))
            GiveClue(player);
        else
        {
            me->SetImmuneToPC(false);
            AttackStart(player);
        }

        return false;
    }

    void GiveClue(Player* player)
    {
        _events.CancelEventGroup(Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
        me->SetFacingToObject(player);

        uint16 slot = player->FindQuestSlot(Quests::MurderWasTheCaseThatTheyGaveMe);

        for (uint8 i = 0; i < HoboClues.size(); i++)
        {
            if (player->GetQuestSlotCounter(slot, i) == 0)
            {
                HoboClueData const& data = HoboClues[i];

                player->CastSpell(player, data.SpellID);
                Talk(data.TextID, player);

                me->DespawnOrUnsummon(12s);
                return;
            }
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        me->SetAIAnimKitId(0);
        _events.CancelEventGroup(Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);

        if (!who->IsPlayer())
            return;

        Talk(_bribeFailed ? Text::HoboText::HoboAggroBribe : Text::HoboText::HoboAggroConvince, who);
    }

    void DamageTaken(Unit* /*killer*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_flee && me->HealthBelowPctDamaged(20, damage))
        {
            _flee = true;
            me->DoFleeToGetAssistance();
            Talk(Text::HoboText::HoboFlee);
        }
    }

    void JustDied(Unit* who) override
    {
        if (Creature* creature = who->ToCreature())
            creature->AI()->DoAction(Actions::MurderWasTheCaseThatTheyGaveMe::HoboAggroActionDone);
        DoCastSelf(Spells::SummonRagamuffinLooter);
    }

    void Reset() override
    {
        ScriptedAI::Reset();
        _events.Reset();
        _bribeFailed = false;
        _hoboRage = false;
        _flee = false;
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetImmuneToPC(true);
        _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 100ms, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case Actions::MurderWasTheCaseThatTheyGaveMe::HoboAggroAction:
                if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID))
                {
                    _hoboRage = true;
                    me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                    me->PauseMovement();
                    me->SetFacingToObject(target);
                    AttackStart(target);
                }
                break;
            case Actions::MurderWasTheCaseThatTheyGaveMe::HoboAggroActionDone:
                _hoboRage = false;
                break;
            default:
                return;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _targetGUID = guid;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case Events::MurderWasTheCaseThatTheyGaveMe::HoboTalk:
                    me->PauseMovement();
                    Talk(Text::HoboText::HoboEvent);
                    _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 6s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                case Events::MurderWasTheCaseThatTheyGaveMe::JackpotIntro:
                    me->PauseMovement();
                    Talk(Text::HoboText::HoboJackpotIntro);
                    _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::JackpotMiddle, 2s + 500ms, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                case Events::MurderWasTheCaseThatTheyGaveMe::JackpotMiddle:
                    me->SetAIAnimKitId(648);
                    Talk(Text::HoboText::HoboJackpotEnd);
                    _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::JackpotEnd, 6s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                case Events::MurderWasTheCaseThatTheyGaveMe::JackpotEnd:
                    me->SetAIAnimKitId(0);
                    _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 4s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                case Events::MurderWasTheCaseThatTheyGaveMe::HoboCry:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                    me->PauseMovement();
                    _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 2s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                case Events::MurderWasTheCaseThatTheyGaveMe::PropertyRage:
                {
                    uint32 creatureId = RAND(Creatures::HomelessStormwindCitizen1, Creatures::HomelessStormwindCitizen2, Creatures::Transient, Creatures::WestPlainDrifter);
                    if (Creature* creature = GetClosestCreatureWithEntry(me, creatureId, 25.0f))
                    {
                        if (!creature->IsAlive() || creature->IsInCombat())
                        {
                            _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 100ms, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                            return;
                        }
                        _hoboRage = true;
                        Talk(Text::HoboText::HoboPropertyRage);
                        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                        me->PauseMovement();
                        me->CastSpell(creature, Spells::HoboAggro, true);
                        me->SetFacingToObject(creature);
                    }
                    else
                        _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove, 100ms, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    break;
                }
                case Events::MurderWasTheCaseThatTheyGaveMe::ResumeMove:
                    me->ResumeMovement();
                    if (roll_chance(50)) // prevent spam
                    {
                        if (roll_chance(70)) // chance to trigger simple talk event
                            _events.ScheduleEvent(Events::MurderWasTheCaseThatTheyGaveMe::HoboTalk, 30s, 80s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                        else
                            _events.ScheduleEvent(urand(Events::MurderWasTheCaseThatTheyGaveMe::JackpotIntro, Events::MurderWasTheCaseThatTheyGaveMe::PropertyRage), 30s, 80s, Events::MurderWasTheCaseThatTheyGaveMe::GroupOOC);
                    }
                    else
                        _events.Repeat(30s, 80s);
                    break;
                default:
                    break;
            }
        }

        if (!_hoboRage)
            if (!UpdateVictim())
                return;
    }

private:
    EventMap _events;
    ObjectGuid _targetGUID;
    bool _bribeFailed;
    bool _hoboRage;
    bool _flee;
};

// 79169 - Summon Ragamuffin Looter
class spell_westfall_summon_ragamuffin_looter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
            {
                Spells::SummonRagamuffinLooter1,
                Spells::SummonRagamuffinLooter2,
                Spells::SummonRagamuffinLooter3,
                Spells::SummonRagamuffinLooter4
            });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, Spells::SummonRagamuffinLooter1, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        caster->CastSpell(caster, Spells::SummonRagamuffinLooter2, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        caster->CastSpell(caster, Spells::SummonRagamuffinLooter3, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        caster->CastSpell(caster, Spells::SummonRagamuffinLooter4, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_westfall_summon_ragamuffin_looter::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79168 - Hobo Aggro
class spell_westfall_aggro_hobo : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* creature = GetHitCreature())
        {
            creature->AI()->SetGUID(GetCaster()->GetGUID(), 0);
            creature->AI()->DoAction(Actions::MurderWasTheCaseThatTheyGaveMe::HoboAggroAction);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_westfall_aggro_hobo::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79528 - Potion of Shrouding
// A player who gains the aura while already standing in the Mortwake's Tower top floor areatrigger sends no
// entry packet: run the trigger's script for them (the SmartTrigger evaluates its own conditions).
class spell_westfall_potion_of_shrouding : public AuraScript
{
    static constexpr uint32 QuestSecretsOfTheTower = 26290;
    static constexpr uint32 NpcShadowyFigure = 42662;

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsAlive() || player->GetQuestStatus(QuestSecretsOfTheTower) != QUEST_STATUS_INCOMPLETE)
            return;

        AreaTriggerEntry const* areaTrigger = sAreaTriggerStore.LookupEntry(AreaTriggers::MortwakesTowerTop);
        if (!areaTrigger || !player->IsInAreaTrigger(areaTrigger))
            return;

        // One scene at a time: a Shadowy Figure this player summoned is still present.
        std::list<Creature*> figures;
        player->GetCreatureListWithEntryInGrid(figures, NpcShadowyFigure, 60.0f);
        for (Creature* figure : figures)
            if (figure->IsAlive() && figure->ToTempSummon() && figure->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
            {
                TC_LOG_INFO("scripts.westfall", "Potion of Shrouding on {} in areatrigger 5994: Shadowy Figure {} already present ({} within 60 yd), no second scene", player->GetName(), figure->GetGUID().ToString(), figures.size());
                return;
            }

        TC_LOG_INFO("scripts.westfall", "Potion of Shrouding on {} in areatrigger 5994: running the trigger script", player->GetName());
        sScriptMgr->OnAreaTrigger(player, areaTrigger, true);
    }

    // Where the aura ended: its spell is limited to Mortwake's Tower (area 5289), so an area change strips it.
    // The floor the unit stands on (surface below z + 0.5), the vmap surface below its exact z and the grid height
    // tell a tower exit from an area misread inside the tower.
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->IsInWorld())
            return;

        Map* map = target->GetMap();
        float const x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ();
        TC_LOG_INFO("scripts.westfall", "Potion of Shrouding removed from {} (remove mode {}): area {} zone {} at ({:.2f}, {:.2f}, {:.3f}); floor {:.3f}, vmap below z {:.3f}, grid {:.3f}",
            target->GetName(), uint32(GetTargetApplication()->GetRemoveMode()), target->GetAreaId(), target->GetZoneId(), x, y, z,
            target->GetMapHeight(x, y, z), map->GetHeight(target->GetPhaseShift(), x, y, z, true), map->GetGridHeight(target->GetPhaseShift(), x, y));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_westfall_potion_of_shrouding::AfterApply, EFFECT_0, SPELL_AURA_MOD_INVISIBILITY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_westfall_potion_of_shrouding::AfterRemove, EFFECT_0, SPELL_AURA_MOD_INVISIBILITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 5988 - Areatrigger
class at_westfall_two_shoed_lou_thugs : public AreaTriggerScript
{
public:
    at_westfall_two_shoed_lou_thugs() : AreaTriggerScript("at_westfall_two_shoed_lou_thugs") {}

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*at*/) override
    {
        if (player->IsAlive())
            if (player->GetQuestStatus(Quests::LousPartingThoughts) == QUEST_STATUS_INCOMPLETE)
                if (Creature* lousPartingThoughtsTrigger = player->FindNearestCreature(Creatures::LousPartingThoughtsTrigger, 50.0f, true))
                    lousPartingThoughtsTrigger->AI()->SetGUID(player->GetGUID(), 0);

        return true;
    }
};

// 42387 - Westfall Thug
struct npc_westfall_thug : public ScriptedAI
{
    npc_westfall_thug(Creature* creature) : ScriptedAI(creature) {}

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (TempSummon* summon = me->ToTempSummon())
            if (Creature* summoner = summon->GetSummonerCreatureBase())
                summoner->AI()->DoAction(Actions::LousPartingThoughts::ThugReset);

        me->DespawnOrUnsummon();
    }

    void JustDied(Unit* /*who*/) override
    {
        if (TempSummon* summon = me->ToTempSummon())
            if (Creature* summoner = summon->GetSummonerCreatureBase())
                summoner->AI()->SetData(0, Data::DataThugDeath);
    }
};

Position constexpr ThugPos[4] =
{
    { -9859.36f, 1332.42f, 41.9859f, 2.49582f  },
    { -9862.52f, 1332.08f, 41.9859f, 0.855211f },
    { -9863.49f, 1335.49f, 41.9859f, 5.63741f  },
    { -9860.43f, 1335.46f, 41.9859f, 4.11898f  },
};

// 42562 - Lous Parting Thoughts Trigger
struct npc_westfall_lous_parting_thoughts_trigger : public ScriptedAI
{
    npc_westfall_lous_parting_thoughts_trigger(Creature* creature) : ScriptedAI(creature), _summonGUIDs(), _thugDeathCount(0) {}

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_eventInvokerGUID.IsEmpty())
            return;

        _eventInvokerGUID = guid;

        _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay0, 0s);
    }

    void SetData(uint32 /*type*/, uint32 data) override
    {
        if (data == Data::DataThugDeath)
        {
            _thugDeathCount++;

            if (_thugDeathCount >= 4)
            {
                _events.ScheduleEvent(Events::LousPartingThoughts::ThugCredit, 0s);
                DoAction(Actions::LousPartingThoughts::ThugReset);
            }
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case Actions::LousPartingThoughts::ThugReset:
                _events.ScheduleEvent(Events::LousPartingThoughts::SummonThugs, 60s);
                break;
        }
    }

    void JustAppeared() override
    {
        _events.ScheduleEvent(Events::LousPartingThoughts::SummonThugs, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);

            switch (eventId)
            {
                case Events::LousPartingThoughts::SummonThugs:
                    for (uint8 i = 0; i < 4; i++)
                    {
                        if (Creature* thug = me->SummonCreature(Creatures::Thug, ThugPos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60s))
                            _summonGUIDs[i] = thug->GetGUID();
                    }
                    _eventInvokerGUID = ObjectGuid::Empty;
                    _thugDeathCount = 0;
                    // A player already standing in the areatrigger sends no packet for the respawn: start their scene.
                    if (AreaTriggerEntry const* areaTrigger = sAreaTriggerStore.LookupEntry(AreaTriggers::TwoShoedLouThugs))
                    {
                        std::vector<Player*> players;
                        me->GetPlayerListInGrid(players, 50.0f);
                        for (Player* player : players)
                        {
                            if (player->IsAlive() && player->GetQuestStatus(Quests::LousPartingThoughts) == QUEST_STATUS_INCOMPLETE
                                && player->IsInAreaTrigger(areaTrigger))
                            {
                                SetGUID(player->GetGUID(), 0);
                                break;
                            }
                        }
                    }
                    break;
                case Events::LousPartingThoughts::ThugSay0:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summonGUIDs[0]);
                    if (invoker && thug1)
                        thug1->AI()->Talk(Text::ThugText::ThugSay0, invoker);
                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay1, 5s);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay1:
                {
                    Creature* thug2 = ObjectAccessor::GetCreature(*me, _summonGUIDs[1]);
                    if (invoker && thug2)
                        thug2->AI()->Talk(Text::ThugText::ThugSay1, invoker);
                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay2, 5s);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay2:
                {
                    Creature* thug2 = ObjectAccessor::GetCreature(*me, _summonGUIDs[1]);
                    if (invoker && thug2)
                        thug2->AI()->Talk(Text::ThugText::ThugSay2, invoker);
                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay3, 8s + 500ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay3:
                {
                    Creature* thug3 = ObjectAccessor::GetCreature(*me, _summonGUIDs[2]);
                    if (invoker && thug3)
                        thug3->AI()->Talk(Text::ThugText::ThugSay3, invoker);
                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay4, 5s);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay4:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summonGUIDs[0]);
                    if (invoker && thug1)
                    {
                        thug1->AI()->Talk(Text::ThugText::ThugSay4, invoker);

                        for (ObjectGuid const& guid : _summonGUIDs)
                            if (Creature* thug = ObjectAccessor::GetCreature(*me, guid))
                                thug->SetFacingToObject(invoker);
                    }

                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay5, 8s + 500ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay5:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summonGUIDs[0]);
                    if (invoker && thug1)
                        thug1->AI()->Talk(Text::ThugText::ThugSay5, invoker);

                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugSay6, 5s);
                    break;
                }
                case Events::LousPartingThoughts::ThugSay6:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summonGUIDs[0]);
                    if (invoker && thug1)
                    {
                        thug1->AI()->Talk(Text::ThugText::ThugSay6, invoker);

                        for (ObjectGuid const& guid : _summonGUIDs)
                            if (Creature* thug = ObjectAccessor::GetCreature(*me, guid))
                            {
                                thug->SetImmuneToAll(false);
                                thug->AI()->AttackStart(invoker);
                            }
                    }
                    break;
                }
                case Events::LousPartingThoughts::ThugCredit:
                {
                    if (invoker)
                    {
                        invoker->CastSpell(invoker, Spells::HoboInformation, TriggerCastFlags(TRIGGERED_FULL_MASK));

                        // HoboInformation credits its caster only: credit every other player who fought
                        // the Thugs (their tap lists; the corpses stay 60 s) or is in the invoker's group.
                        GuidUnorderedSet creditGUIDs;
                        for (ObjectGuid const& thugGUID : _summonGUIDs)
                            if (Creature* thug = ObjectAccessor::GetCreature(*me, thugGUID))
                                for (ObjectGuid const& tapperGUID : thug->GetTapList())
                                    creditGUIDs.insert(tapperGUID);

                        if (Group* group = invoker->GetGroup())
                            for (GroupReference const& itr : group->GetMembers())
                                creditGUIDs.insert(itr.GetSource()->GetGUID());

                        creditGUIDs.erase(invoker->GetGUID());

                        for (ObjectGuid const& creditGUID : creditGUIDs)
                        {
                            Player* player = ObjectAccessor::GetPlayer(*me, creditGUID);
                            if (!player || player->GetQuestStatus(Quests::LousPartingThoughts) != QUEST_STATUS_INCOMPLETE || player->GetDistance(me) > 75.f)
                                continue;

                            player->CastSpell(player, Spells::HoboInformation, TriggerCastFlags(TRIGGERED_FULL_MASK));
                        }
                    }
                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugShoot1, 1s + 500ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugShoot1:
                {
                    if (invoker)
                        me->PlayDistanceSound(Sounds::Shooting, invoker);

                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugShoot2, 1s + 200ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugShoot2:
                {
                    if (invoker)
                        me->PlayDistanceSound(Sounds::Shooting, invoker);

                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugScream, 1s + 200ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugScream:
                {
                    if (invoker)
                        me->PlayDistanceSound(Sounds::Scream, invoker);

                    _events.ScheduleEvent(Events::LousPartingThoughts::ThugWarning, 2s + 500ms);
                    break;
                }
                case Events::LousPartingThoughts::ThugWarning:
                {
                    if (invoker)
                        Talk(Text::ThugText::SayWarning, invoker);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _eventInvokerGUID;
    std::array<ObjectGuid, 4> _summonGUIDs;
    uint32 _thugDeathCount;
};

// 42390 - Areatrigger
class at_westfall_small_time_hustler : public AreaTriggerScript
{
public:
    at_westfall_small_time_hustler() : AreaTriggerScript("at_westfall_small_time_hustler") {}

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*at*/) override
    {
        if (player->IsAlive())
            if (Creature* lousPartingThoughtsTrigger = player->FindNearestCreature(Creatures::SmallTimeHustler, 10.0f, true))
                lousPartingThoughtsTrigger->AI()->SetGUID(player->GetGUID(), 0);

        return true;
    }
};

// 42390 - Small Time Hustler
struct npc_westfall_small_time_hustler : public ScriptedAI
{
    npc_westfall_small_time_hustler(Creature* creature) : ScriptedAI(creature) {}

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_eventInvokerGUID.IsEmpty())
            return;

        _eventInvokerGUID = guid;

        _events.ScheduleEvent(Events::LousPartingThoughts::HustlerSay0, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case Events::LousPartingThoughts::HustlerSay0:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                    {
                        me->SetFacingToObject(invoker);
                        Talk(Text::SmallTimeHustlerText::HustlerSay0, invoker);
                        _events.ScheduleEvent(Events::LousPartingThoughts::HustlerSay1, 4s);
                    }
                    break;
                }
                case Events::LousPartingThoughts::HustlerSay1:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                    {
                        Talk(Text::SmallTimeHustlerText::HustlerSay1, invoker);
                        _events.ScheduleEvent(Events::LousPartingThoughts::HustlerEventReset, 60s);
                    }
                    break;
                }
                case Events::LousPartingThoughts::HustlerEventReset:
                {
                    _eventInvokerGUID = ObjectGuid::Empty;
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _eventInvokerGUID;
};

// 42693 - Vision of the Past (quest 26320 "A Vision of the Past")
// Item 58147 casts 79586 at the spell focus 204039 in the Deadmines entrance: it summons this vehicle and seats the
// caster with 79587 (control vehicle, screen effect 765, phase 231). The vehicle carries the passenger to Ironclad
// Cove five years ago: five Alliance adventurers kill Edwin VanCleef, the party leaves, young Vanessa VanCleef finds
// his body; the passenger is credited with 79620 (SPELL_EFFECT_QUEST_COMPLETE 26320) and set down at the entrance.
// The victory and leave lines follow Edwin's death (SummonedCreatureDies); a fight that has not ended by FightLimit
// ends with Edwin's death too, and a scene that has not credited by SceneLimit credits and returns.
namespace VisionOfThePast
{
    static constexpr uint32 Edwin = 639;
    static constexpr uint32 Vanessa = 42371;
    static constexpr uint32 Warrior = 42699;
    static constexpr uint32 Rogue = 42700;
    static constexpr uint32 Hunter = 42701;
    static constexpr uint32 Mage = 42702;
    static constexpr uint32 Priest = 42703;
    static constexpr uint32 DefiasBlackguard = 636;     // Edwin's 5200 "VanCleef's Allies"

    static constexpr uint32 SpellCredit = 79620;
    static constexpr uint32 SpellPowerWordFortitude = 13864;
    static constexpr uint32 QuestVisionOfThePast = 26320;
    static constexpr uint32 PhaseVision = 231;          // 79587 effect 2 (SPELL_AURA_PHASE) on the passenger
    static constexpr uint32 FactionVisionDefias = 1771; // FactionTemplate 1771: enemy of 1770, the adventurers' faction
    static constexpr uint32 PathId = 4269300;

    static constexpr uint8 TextVisionIntro = 0;
    static constexpr uint8 TextWarriorNowhere = 0;
    static constexpr uint8 TextWarriorFaceUs = 1;
    static constexpr uint8 TextWarriorVictory = 2;
    static constexpr uint8 TextWarriorReturn = 3;
    static constexpr uint8 TextVanessaDaddy = 0;

    enum SceneEvents : uint32
    {
        EventTeleport = 1,
        EventStartPath,
        EventSummon,
        EventTaunt0,
        EventTaunt1,
        EventEngage,
        EventFightCheck,
        EventFightLimit,
        EventVictory,
        EventReturnLine,
        EventLeave,
        EventVanessa,
        EventVanessaTalk,
        EventCredit,
        EventReturn,
        EventEject,
        EventSceneLimit,
    };

    static constexpr Position EntryPosition = { -97.6376f, -690.562f, 24.3914f };
    static constexpr Position LeavePosition = { -19.5636f, -377.193f, 60.8038f };
    static constexpr Position EdwinPosition = { -86.0902f, -819.3812f, 39.3065f, 6.176f };
    static constexpr Position AdventurerSpawn = { -47.6163f, -808.856f, 42.8273f };
    static constexpr Position WarriorForward = { -64.4392f, -819.938f, 41.2188f };
    static constexpr Position AdventurersLeave = { -68.508f, -898.203f, 14.2018f };
    // Where the ranged adventurers stand behind the warrior (the reference script read them from bunny spawns).
    static constexpr Position MageStand = { -58.5f, -813.5f, 41.9f };
    static constexpr Position PriestStand = { -58.5f, -826.0f, 41.9f };
    static constexpr Position HunterStand = { -55.0f, -819.5f, 42.2f };

    static constexpr std::array<uint32, 5> AdventurerEntries = { Warrior, Rogue, Hunter, Mage, Priest };
}

struct npc_westfall_vision_of_the_past : public ScriptedAI
{
    npc_westfall_vision_of_the_past(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    void InitializeAI() override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
    }

    // The passenger's control (79587, SPELL_AURA_CONTROL_VEHICLE) charms the vehicle: keep this AI (the default
    // schedules the possessed AI and the scene would stop).
    void OnCharmed(bool /*isNew*/) override { }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        using namespace VisionOfThePast;
        if (apply)
        {
            if (!_passengerGUID.IsEmpty() || who->GetTypeId() != TYPEID_PLAYER)
                return;
            _passengerGUID = who->GetGUID();
            // The passenger sees phase 231 only (79587): the vehicle and everything it summons (the summons inherit
            // its phase shift) are put in it.
            PhasingHandler::AddPhase(me, PhaseVision, true);
            TC_LOG_INFO("server.scripts", "Vision of the Past {}: {} boarded (phase {} on the vehicle {}, passenger {})", me->GetGUID().ToString(),
                who->GetName(), PhaseVision, me->GetPhaseShift().HasPhase(PhaseVision), who->GetPhaseShift().HasPhase(PhaseVision));
            SceneTalk(me, TextVisionIntro, who);
            _events.ScheduleEvent(EventTeleport, 500ms);
            _events.ScheduleEvent(EventSceneLimit, 240s);
            return;
        }

        if (who->GetGUID() != _passengerGUID)
            return;
        if (!_ended)
            TC_LOG_INFO("server.scripts", "Vision of the Past {}: {} left the vehicle before the scene ended (credited {})",
                me->GetGUID().ToString(), who->GetName(), _credited);
        _ended = true;
        _events.Reset();
        DespawnScene();
        me->DespawnOrUnsummon(1s);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId != VisionOfThePast::PathId || _summoned)
            return;
        _events.RescheduleEvent(VisionOfThePast::EventSummon, 3s);
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (summon->GetEntry() == VisionOfThePast::Edwin)
        {
            TC_LOG_INFO("server.scripts", "Vision of the Past {}: Edwin VanCleef died (killer {})", me->GetGUID().ToString(),
                killer ? killer->GetName() : std::string("none"));
            EdwinDown();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace VisionOfThePast;
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EventTeleport:
                    me->NearTeleportTo(EntryPosition);
                    _events.ScheduleEvent(EventStartPath, 3s);
                    break;
                case EventStartPath:
                    me->GetMotionMaster()->MovePath(WaypointPath(PathId, {
                            WaypointNode(0, -96.52084f, -701.3229f, 26.23725f),
                            WaypointNode(1, -72.31250f, -732.9184f, 34.70948f),
                            WaypointNode(2, -40.28125f, -763.7830f, 43.54280f),
                            WaypointNode(3, -2.12500f, -818.7014f, 57.04280f),
                            WaypointNode(4, -27.65799f, -850.7101f, 57.04280f),
                            WaypointNode(5, -63.17188f, -829.3177f, 47.68164f)
                        }, WaypointMoveType::Run, WaypointPathFlags::FlyingPath), false, {}, 10.0f);
                    // The path ends in WaypointPathEnded; a path that does not end is not waited on forever.
                    _events.ScheduleEvent(EventSummon, 45s);
                    break;
                case EventSummon:
                    SummonScene();
                    break;
                case EventTaunt0:
                    SceneTalk(Adventurer(0), TextWarriorNowhere);
                    if (Creature* priest = Adventurer(4))
                        priest->CastSpell(priest, SpellPowerWordFortitude, true);
                    break;
                case EventTaunt1:
                    SceneTalk(Adventurer(0), TextWarriorFaceUs);
                    break;
                case EventEngage:
                    Engage();
                    break;
                case EventFightCheck:
                    FightCheck();
                    if (!_edwinDown)
                        _events.Repeat(500ms);
                    break;
                case EventFightLimit:
                    if (_edwinDown)
                        break;
                    if (Creature* edwin = ObjectAccessor::GetCreature(*me, _edwinGUID); edwin && edwin->IsAlive())
                    {
                        Creature* warrior = Adventurer(0);
                        TC_LOG_INFO("server.scripts", "Vision of the Past {}: the fight reached its limit, Edwin VanCleef at {:.0f}% health dies",
                            me->GetGUID().ToString(), edwin->GetHealthPct());
                        if (warrior)
                            Unit::Kill(warrior, edwin);
                        else
                            edwin->KillSelf();
                    }
                    if (!_edwinDown)
                        EdwinDown();
                    break;
                case EventVictory:
                    if (Creature* warrior = Adventurer(0))
                        SceneTalk(warrior, TextWarriorVictory);
                    else
                        TC_LOG_INFO("server.scripts", "Vision of the Past {}: no Alliance Warrior alive for the victory line", me->GetGUID().ToString());
                    _events.ScheduleEvent(EventReturnLine, 5s);
                    break;
                case EventReturnLine:
                    SceneTalk(Adventurer(0), TextWarriorReturn);
                    _events.ScheduleEvent(EventLeave, 4s);
                    break;
                case EventLeave:
                    for (std::size_t i = 0; i < _adventurers.size(); ++i)
                        if (Creature* adventurer = Adventurer(i))
                        {
                            adventurer->SetWalk(false);
                            adventurer->GetMotionMaster()->MovePoint(2, AdventurersLeave);
                            adventurer->DespawnOrUnsummon(10s);
                        }
                    _events.ScheduleEvent(EventVanessa, 6s);
                    break;
                case EventVanessa:
                    SummonVanessa();
                    _events.ScheduleEvent(EventVanessaTalk, 6s);
                    break;
                case EventVanessaTalk:
                    if (Creature* vanessa = ObjectAccessor::GetCreature(*me, _vanessaGUID))
                    {
                        if (Creature* edwin = ObjectAccessor::GetCreature(*me, _edwinGUID))
                            vanessa->SetFacingToObject(edwin);
                        SceneTalk(vanessa, TextVanessaDaddy);
                    }
                    _events.ScheduleEvent(EventCredit, 6s);
                    break;
                case EventCredit:
                    Credit();
                    _events.ScheduleEvent(EventReturn, 3s);
                    break;
                case EventSceneLimit:
                    if (_credited)
                        break;
                    TC_LOG_INFO("server.scripts", "Vision of the Past {}: the scene reached its limit, crediting and returning", me->GetGUID().ToString());
                    _events.Reset();
                    Credit();
                    _events.ScheduleEvent(EventReturn, 1s);
                    break;
                case EventReturn:
                    me->GetMotionMaster()->Clear();
                    me->NearTeleportTo(LeavePosition);
                    _events.ScheduleEvent(EventEject, 1s);
                    break;
                case EventEject:
                {
                    _ended = true;
                    DespawnScene();
                    if (Player* passenger = ObjectAccessor::GetPlayer(*me, _passengerGUID); passenger && passenger->GetVehicleBase() == me)
                    {
                        TC_LOG_INFO("server.scripts", "Vision of the Past {}: {} set down at the entrance ({:.1f}, {:.1f}, {:.1f})",
                            me->GetGUID().ToString(), passenger->GetName(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
                        passenger->ExitVehicle();
                    }
                    me->DespawnOrUnsummon(1s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    // The scene's lines, each logged with its BroadcastText so the order is visible in Server.log.
    void SceneTalk(Creature* speaker, uint8 group, WorldObject const* whisperTarget = nullptr)
    {
        if (!speaker)
            return;
        speaker->AI()->Talk(group, whisperTarget);
        TC_LOG_INFO("server.scripts", "Vision of the Past {}: {} ({}) says text group {}", me->GetGUID().ToString(), speaker->GetName(),
            speaker->GetEntry(), group);
    }

    Creature* Adventurer(std::size_t index) const
    {
        Creature* adventurer = ObjectAccessor::GetCreature(*me, _adventurers[index]);
        return adventurer && adventurer->IsAlive() ? adventurer : nullptr;
    }

    void SummonScene()
    {
        using namespace VisionOfThePast;
        if (_summoned)
            return;
        _summoned = true;
        me->GetMotionMaster()->Clear();
        Creature* edwin = me->SummonCreature(Edwin, EdwinPosition, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2min);
        if (!edwin)
        {
            TC_LOG_INFO("server.scripts", "Vision of the Past {}: Edwin VanCleef could not be summoned", me->GetGUID().ToString());
            EdwinDown();
            return;
        }
        _edwinGUID = edwin->GetGUID();
        // The vision's actors fight each other, never the passenger: no player is a target for them (79587 hides the
        // passenger in the vehicle, which stays in reach of Edwin's aggro radius above the cove).
        edwin->SetImmuneToPC(true);
        edwin->SetReactState(REACT_PASSIVE);

        for (std::size_t i = 0; i < AdventurerEntries.size(); ++i)
            if (Creature* adventurer = me->SummonCreature(AdventurerEntries[i], AdventurerSpawn, TEMPSUMMON_TIMED_DESPAWN, 5min))
            {
                _adventurers[i] = adventurer->GetGUID();
                adventurer->SetReactState(REACT_PASSIVE);
            }

        if (Creature* warrior = Adventurer(0))
        {
            warrior->GetMotionMaster()->MovePoint(1, WarriorForward);
            if (Creature* rogue = Adventurer(1))
                rogue->GetMotionMaster()->MoveFollow(warrior, 2.0f, float(M_PI));
        }
        if (Creature* hunter = Adventurer(2))
            hunter->GetMotionMaster()->MovePoint(1, HunterStand);
        if (Creature* mage = Adventurer(3))
            mage->GetMotionMaster()->MovePoint(1, MageStand);
        if (Creature* priest = Adventurer(4))
            priest->GetMotionMaster()->MovePoint(1, PriestStand);

        TC_LOG_INFO("server.scripts", "Vision of the Past {}: in Ironclad Cove at ({:.1f}, {:.1f}, {:.1f}); Edwin VanCleef {} and {} adventurers summoned (passenger sees Edwin: {})",
            me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), _edwinGUID.ToString(),
            std::count_if(_adventurers.begin(), _adventurers.end(), [](ObjectGuid const& g) { return !g.IsEmpty(); }),
            [&]() { Player* p = ObjectAccessor::GetPlayer(*me, _passengerGUID); return p && p->CanSeeOrDetect(edwin); }());

        _events.ScheduleEvent(EventTaunt0, 6s);
        _events.ScheduleEvent(EventTaunt1, 11s);
        _events.ScheduleEvent(EventEngage, 15s);
    }

    void Engage()
    {
        using namespace VisionOfThePast;
        Creature* edwin = ObjectAccessor::GetCreature(*me, _edwinGUID);
        if (!edwin || !edwin->IsAlive())
        {
            EdwinDown();
            return;
        }
        edwin->SetReactState(REACT_AGGRESSIVE);
        for (std::size_t i = 0; i < _adventurers.size(); ++i)
            if (Creature* adventurer = Adventurer(i))
            {
                adventurer->SetReactState(REACT_AGGRESSIVE);
                adventurer->SetFacingToObject(edwin);
                adventurer->AI()->AttackStart(edwin);
            }
        if (Creature* warrior = Adventurer(0))
            edwin->AI()->AttackStart(warrior);
        TC_LOG_INFO("server.scripts", "Vision of the Past {}: the fight begins", me->GetGUID().ToString());
        _events.ScheduleEvent(EventFightCheck, 500ms);
        _events.ScheduleEvent(EventFightLimit, 60s);
    }

    // Edwin's own SmartAI calls his allies (5200, Defias Blackguard 636): they join his side of the vision - his
    // faction, no player as a target - and leave with him.
    void FightCheck()
    {
        using namespace VisionOfThePast;
        Creature* edwin = ObjectAccessor::GetCreature(*me, _edwinGUID);
        if (!edwin || !edwin->IsAlive())
        {
            if (!_edwinDown)
                EdwinDown();
            return;
        }
        std::list<Creature*> allies;
        edwin->GetCreatureListWithEntryInGrid(allies, DefiasBlackguard, 60.0f);
        for (Creature* ally : allies)
        {
            TempSummon const* summon = ally->ToTempSummon();
            if (!summon || summon->GetSummonerGUID() != _edwinGUID || std::find(_edwinAllies.begin(), _edwinAllies.end(), ally->GetGUID()) != _edwinAllies.end())
                continue;
            _edwinAllies.push_back(ally->GetGUID());
            ally->SetFaction(FactionVisionDefias);
            ally->SetImmuneToPC(true);
            for (std::size_t i = 0; i < _adventurers.size(); ++i)
                if (Creature* adventurer = Adventurer(i))
                {
                    ally->AI()->AttackStart(adventurer);
                    break;
                }
        }
    }

    void EdwinDown()
    {
        using namespace VisionOfThePast;
        if (_edwinDown)
            return;
        _edwinDown = true;
        _events.CancelEvent(EventFightCheck);
        _events.CancelEvent(EventFightLimit);
        for (ObjectGuid const& guid : _edwinAllies)
            if (Creature* ally = ObjectAccessor::GetCreature(*me, guid))
                ally->DespawnOrUnsummon();
        for (std::size_t i = 0; i < _adventurers.size(); ++i)
            if (Creature* adventurer = Adventurer(i))
            {
                adventurer->CombatStop(true);
                adventurer->SetReactState(REACT_PASSIVE);
                adventurer->GetMotionMaster()->Clear();
                adventurer->StopMoving();
            }
        _events.ScheduleEvent(EventVictory, 2s);
    }

    void SummonVanessa()
    {
        using namespace VisionOfThePast;
        Creature* edwin = ObjectAccessor::GetCreature(*me, _edwinGUID);
        Position const from = edwin ? edwin->GetNearPosition(10.0f, float(M_PI)) : EdwinPosition;
        Creature* vanessa = me->SummonCreature(Vanessa, from, TEMPSUMMON_TIMED_DESPAWN, 1min);
        if (!vanessa)
            return;
        _vanessaGUID = vanessa->GetGUID();
        vanessa->SetWalk(true);
        if (edwin)
            vanessa->GetMotionMaster()->MovePoint(1, edwin->GetNearPosition(1.5f, float(M_PI)));
    }

    void Credit()
    {
        using namespace VisionOfThePast;
        if (_credited)
            return;
        _credited = true;
        Player* passenger = ObjectAccessor::GetPlayer(*me, _passengerGUID);
        if (!passenger)
        {
            TC_LOG_INFO("server.scripts", "Vision of the Past {}: no passenger to credit", me->GetGUID().ToString());
            return;
        }
        QuestStatus const before = passenger->GetQuestStatus(QuestVisionOfThePast);
        passenger->CastSpell(passenger, SpellCredit, true);
        TC_LOG_INFO("server.scripts", "Vision of the Past {}: {} cast {} - quest {} status {} -> {}", me->GetGUID().ToString(),
            passenger->GetName(), SpellCredit, QuestVisionOfThePast, uint32(before), uint32(passenger->GetQuestStatus(QuestVisionOfThePast)));
    }

    void DespawnScene()
    {
        for (ObjectGuid const& guid : _edwinAllies)
            if (Creature* ally = ObjectAccessor::GetCreature(*me, guid))
                ally->DespawnOrUnsummon();
        _edwinAllies.clear();
        _summons.DespawnAll();
    }

    EventMap _events;
    SummonList _summons;
    ObjectGuid _passengerGUID;
    ObjectGuid _edwinGUID;
    ObjectGuid _vanessaGUID;
    std::array<ObjectGuid, 5> _adventurers = { };
    std::vector<ObjectGuid> _edwinAllies;
    bool _summoned = false;
    bool _edwinDown = false;
    bool _credited = false;
    bool _ended = false;
};
}

void AddSC_westfall()
{
    using namespace Scripts::EasternKingdoms::Westfall;

    // Creature
    RegisterCreatureAI(npc_westfall_overloaded_harvest_golem);
    RegisterCreatureAI(npc_westfall_hobo_witness);
    RegisterCreatureAI(npc_westfall_thug);
    RegisterCreatureAI(npc_westfall_lous_parting_thoughts_trigger);
    RegisterCreatureAI(npc_westfall_small_time_hustler);
    RegisterCreatureAI(npc_westfall_vision_of_the_past);

    // Areatrigger
    new at_westfall_two_shoed_lou_thugs();
    new at_westfall_small_time_hustler();

    // Spells
    RegisterSpellScript(spell_westfall_unbound_energy);
    RegisterSpellScript(spell_westfall_reaping_blows);
    RegisterSpellScript(spell_westfall_wake_harvest_golem);
    RegisterSpellScript(spell_westfall_summon_lous_house);
    RegisterSpellScript(spell_westfall_quest_credit_jangolode_event);
    RegisterSpellScript(spell_westfall_despawn_jangolode_actor);
    RegisterSpellScript(spell_westfall_livin_the_life_ping_glubtok);
    RegisterSpellScript(spell_westfall_livin_the_life_ping_figure);
    RegisterSpellScript(spell_westfall_summon_ragamuffin_looter);
    RegisterSpellScript(spell_westfall_aggro_hobo);
    RegisterSpellScript(spell_westfall_potion_of_shrouding);
}
