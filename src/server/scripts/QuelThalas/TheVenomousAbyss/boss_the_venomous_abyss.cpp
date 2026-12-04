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

#include "Containers.h"
#include "Creature.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "StringFormat.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "the_venomous_abyss.h"

namespace
{
enum VenomousAbyssSpells : uint32
{
    // Nek'zali the Soulcoiler
    SPELL_SOULCOIL_IGNITION_PRECAST = 1293664, // 3 s cast before each Soulcoil Ignition
    SPELL_SOULCOIL_IGNITION         = 1285681, // 4 s self aura, periodic dummy -> 1287301 every second
    SPELL_SOULCOIL_IGNITION_DAMAGE  = 1287301,
    SPELL_SOULCOIL_RITE             = 1288772, // raid damage + stacking damage over time
    SPELL_ESSENCE_REND              = 1287426, // dummy, up to 4 players
    SPELL_ESSENCE_REND_LINE         = 1287427, // 5 s dummy aura; on expiry 1287434 lands
    SPELL_ESSENCE_REND_DEBUFF       = 1287434, // magic damage over time
    SPELL_RESTLESS_AMANI            = 1295397, // dummy: the Restless Amani rise
    SPELL_RESTLESS_AMANI_SUMMON     = 1290322, // summons 261509 at a dest
    SPELL_GRAVEBOUND_ADVANCE        = 1287533, // the Restless Amani's own aura
    SPELL_POSSESSION_BARRAGE        = 1292036, // dummy, 1 player
    SPELL_POSSESSION_BARRAGE_CAST   = 1284103, // 6 s cast, then 2 s aura ticking every 500 ms
    SPELL_POSSESSION_BARRAGE_BOLT   = 1292034, // the barrage damage at the target
    SPELL_HOLLOWING_STRIKES_PASSIVE = 1284110, // melee proc -> 1284109
    SPELL_HOLLOWING_STRIKES         = 1284109, // tank stacks
    SPELL_RITUAL_OF_AWAKENING       = 1295124, // 1.5 s cast at 50% health
    SPELL_RITUAL_OF_AWAKENING_AURA  = 1289683, // the channel aura while the Echoes live
    SPELL_SOUL_TRANSFER_SUMMON      = 1289902, // summons an Echo of Jawae
    SPELL_TETHER_OF_AWAKENING       = 1289696, // -99% damage taken, a stack per living Echo
    SPELL_SOUL_TRANSFER             = 1292248, // the Echo's 15 s cast
    SPELL_HUNGERING_PYRE            = 1305421, // Nek'zali's Hungering Pyre event
    SPELL_HUNGERING_PYRE_CAST       = 1289855, // the Echo's 7.5 s cast: split damage within 10 yd of a player
    SPELL_HUNGERING_PYRE_MARK       = 1294742, // the Echo's instant mark when the cast begins
    SPELL_SLITHERING_FLAME          = 1294933, // a Hungering Pyre soaked by too few players
    SPELL_UNCOILING_EVENT           = 1290001, // the stage two event
    SPELL_UNCOILING                 = 1290003, // 5 s cast, periodic dummy -> 1292315 every second
    SPELL_UNCOILING_DAMAGE          = 1292315,
    SPELL_INVOKE                    = 1299673, // 5 s cast, Soulcoil Rite when it completes

    // Entombed Sentinels
    SPELL_EMPOWERING_SLAM           = 1284458,
    SPELL_VENOM_COAGULATION         = 1284251, // dummy, 1 player: a Venom Coagulation forms there
    SPELL_VENOM_COAGULATION_AURA    = 1284257, // the add's periodic trigger aura
    SPELL_TOXIC_DROPLETS            = 1284434,
    SPELL_BLIGHTED_BLOOD            = 1284483, // dummy, 2 players
    SPELL_BLIGHTED_BLOOD_DEBUFF     = 1284471,
    SPELL_UNSTABLE_MIASMA           = 1288232, // dummy, 1 player
    SPELL_UNSTABLE_MIASMA_DEBUFF    = 1288260, // 8 s; on expiry Clinging Murk on the players within 8 yd
    SPELL_CLINGING_MURK             = 1288297,
    SPELL_BLOODVENOM_INJECTION      = 1284487,
    SPELL_BLOODVENOM_INJECTION_DOT  = 1284491,
    SPELL_VITRIOLIC_STASIS_BLOOD    = 1284588, // 30 s, Blood of Ula'tek
    SPELL_VITRIOLIC_STASIS_BREATH   = 1284606, // 30 s, Breath of Ula'tek
    SPELL_BERSERK                   = 26662
};

uint32 DungeonEncounterOf(uint32 bossId)
{
    switch (bossId)
    {
        case DATA_NEKZALI: return 3470;
        case DATA_ENTOMBED_SENTINELS: return 3445;
        default: return 0;
    }
}

// One line per boss or add ability: caster, spell, target and the time since the encounter went IN_PROGRESS.
void LogAbility(Unit const* caster, uint32 bossId, uint32 spellId, Unit const* target, std::string_view note = {})
{
    InstanceScript const* instance = caster->GetInstanceScript();
    uint32 const elapsed = instance ? instance->GetData(DATA_ENCOUNTER_ELAPSED + bossId) : 0;
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [{} t={:.1f}s] {} ({}) casts {} {} on {}{}{}", DungeonEncounterOf(bossId),
        elapsed / 1000.0f, caster->GetName(), caster->GetEntry(), spellId, info ? info->SpellName->Str[LOCALE_enUS] : "?",
        target ? target->GetName() : "none", note.empty() ? "" : " - ", note);
}

uint32 GetBossIdOf(uint32 entry)
{
    for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        if (boss.Entry == entry)
            return boss.BossId;
    switch (entry)
    {
        case NPC_RESTLESS_AMANI:
        case NPC_ECHO_OF_JAWAE:
            return DATA_NEKZALI;
        case NPC_VENOM_COAGULATION:
            return DATA_ENTOMBED_SENTINELS;
        default:
            return DATA_NEKZALI;
    }
}

CastSpellExtraArgs Triggered()
{
    return CastSpellExtraArgs(TRIGGERED_FULL_MASK);
}
}

// A boss of The Venomous Abyss; its encounter is the VenomousAbyssBosses row of its entry. An encounter with several
// creatures engages them together and is DONE when every one of them is dead.
struct VenomousAbyssBossAI : public BossAI
{
    VenomousAbyssBossAI(Creature* creature) : BossAI(creature, GetBossIdOf(creature->GetEntry())) { }

    uint32 BossId() const { return GetBossIdOf(me->GetEntry()); }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && !partner->IsInCombat())
                DoZoneInCombat(partner);
        }
    }

    // The corpse loot each player of the map holds for this creature (generated before JustDied runs).
    void LogCorpseLoot() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player const* player = ref.GetSource();
            Loot const* loot = me->GetLootForPlayer(player);
            if (!loot || loot->items.empty())
                continue;

            std::string items;
            for (LootItem const& item : loot->items)
                items += Trinity::StringFormat("{} ", item.itemid);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) corpse loot for {}: {}", me->GetName(), me->GetEntry(), player->GetName(), items);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogCorpseLoot();
        events.Reset();
        summons.DespawnAll();
        scheduler.CancelAll();

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive())
                return;
        }

        instance->SetBossState(BossId(), DONE);
    }

    void Cast(uint32 spellId, Unit* target, bool triggered, std::string_view note = {})
    {
        LogAbility(me, BossId(), spellId, target, note);
        me->CastSpell(target ? target : me, spellId, triggered ? Triggered() : CastSpellExtraArgs());
    }

    void CastAt(uint32 spellId, Position const& pos, std::string_view note = {})
    {
        LogAbility(me, BossId(), spellId, nullptr, note);
        me->CastSpell(pos, spellId, Triggered());
    }

    // An event with a cast time waits for the boss's own cast in progress instead of interrupting it; a triggered
    // channel (Essence Rend's line 1287427) does not hold the timeline.
    bool DelayWhileCasting(uint32 eventId)
    {
        Spell const* current = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!current || current->IsTriggered())
            return false;
        TC_LOG_DEBUG("scripts.venomous_abyss", "The Venomous Abyss: {} event {} waits for the cast of {}", me->GetName(), eventId,
            current ? current->GetSpellInfo()->Id : 0);
        events.ScheduleEvent(eventId, 500ms);
        return true;
    }
};

// The melee-only bosses (the encounters that have no script of their own yet).
struct boss_the_venomous_abyss : public VenomousAbyssBossAI
{
    boss_the_venomous_abyss(Creature* creature) : VenomousAbyssBossAI(creature) { }
};

// 259927 - Nek'zali the Soulcoiler (DungeonEncounter 3470), Normal abilities.
// Stage One until 50% health; the Intermission (Ritual of Awakening) lasts while an Echo of Jawae lives; Stage Two
// (Uncoiling) until death.
struct boss_nekzali_the_soulcoiler : public VenomousAbyssBossAI
{
    boss_nekzali_the_soulcoiler(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Stage : uint8
    {
        STAGE_ONE = 1,
        STAGE_INTERMISSION,
        STAGE_TWO
    };

    enum Events : uint32
    {
        EVENT_IGNITION_PRECAST = 1,
        EVENT_IGNITION,
        EVENT_ESSENCE_REND,
        EVENT_POSSESSION_BARRAGE,
        EVENT_RESTLESS_AMANI,
        EVENT_AMANI_RISE,
        EVENT_RITUAL_CHANNEL,
        EVENT_SOUL_TRANSFER,
        EVENT_SECOND_ECHO,
        EVENT_INVOKE,
        EVENT_ESSENCE_REND_DEBUFF
    };

    static constexpr uint32 EchoCount = 2;

    void Reset() override
    {
        _Reset();
        _stage = STAGE_ONE;
        _ignitionCount = 0;
        _amaniWave = 0;
        _invokeCount = 0;
        _barrageCount = 0;
        _echoes.clear();
        _rended.clear();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetControlled(false, UNIT_STATE_ROOT);
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        me->CastSpell(me, SPELL_HOLLOWING_STRIKES_PASSIVE, Triggered());
        LogStage(STAGE_ONE, me->GetHealthPct());

        events.ScheduleEvent(EVENT_IGNITION_PRECAST, 0ms);
        events.ScheduleEvent(EVENT_ESSENCE_REND, 15s);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 28s);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, 40s);
    }

    static char const* StageName(uint8 stage)
    {
        switch (stage)
        {
            case STAGE_ONE: return "Stage One";
            case STAGE_INTERMISSION: return "Intermission";
            case STAGE_TWO: return "Stage Two";
            default: return "?";
        }
    }

    void LogStage(uint8 stage, float healthPct)
    {
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) stage {} -> {} at {:.1f}% health",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(),
            _stage == stage ? "pull" : StageName(_stage), StageName(stage), healthPct);
        _stage = stage;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_stage == STAGE_ONE && me->HealthBelowPctDamaged(50, damage))
        {
            uint64 const floor = me->CountPctFromMaxHealth(50);
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            StartIntermission(me->GetHealth() > damage ? 100.0f * (me->GetHealth() - damage) / me->GetMaxHealth() : 0.0f);
        }
        else if (_stage == STAGE_INTERMISSION)
            damage = 0; // Tether of Awakening: the Echoes of Jawae protect her until they die
    }

    void StartIntermission(float healthPct)
    {
        LogStage(STAGE_INTERMISSION, healthPct);
        events.Reset();
        _rended.clear();
        me->InterruptNonMeleeSpells(false);
        Cast(SPELL_RITUAL_OF_AWAKENING, me, false);
        events.ScheduleEvent(EVENT_RITUAL_CHANNEL, 1500ms);
        events.ScheduleEvent(EVENT_SOUL_TRANSFER, 11s);
    }

    void StartStageTwo()
    {
        LogStage(STAGE_TWO, me->GetHealthPct());
        events.Reset();
        me->RemoveAurasDueToSpell(SPELL_RITUAL_OF_AWAKENING_AURA);
        me->RemoveAurasDueToSpell(SPELL_TETHER_OF_AWAKENING);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetReactState(REACT_AGGRESSIVE);
        Cast(SPELL_UNCOILING_EVENT, me, true);
        Cast(SPELL_UNCOILING, me, false);
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(victim);

        _barrageCount = 0;
        _invokeCount = 0;
        events.ScheduleEvent(EVENT_INVOKE, 13s);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, 25s);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 45s);
        events.ScheduleEvent(EVENT_ESSENCE_REND, 54500ms);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        summon->SetFaction(me->GetFaction());
        if (summon->GetEntry() == NPC_ECHO_OF_JAWAE && _stage == STAGE_INTERMISSION)
        {
            _echoes.push_back(summon->GetGUID());
            if (Aura* tether = me->GetAura(SPELL_TETHER_OF_AWAKENING))
                tether->ModStackAmount(1);
            else
                me->AddAura(SPELL_TETHER_OF_AWAKENING, me);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) Echo of Jawae {} joins, Tether of Awakening stacks {}",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(), summon->GetGUID().ToString(),
                me->GetAuraCount(SPELL_TETHER_OF_AWAKENING));
            // The first Echo begins its Soul Transfer at once, the second 31.5 s later.
            if (_echoes.size() == 1)
                summon->AI()->DoAction(0);
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_ECHO_OF_JAWAE || _stage != STAGE_INTERMISSION)
            return;

        me->RemoveAuraFromStack(SPELL_TETHER_OF_AWAKENING);
        uint32 alive = 0;
        for (ObjectGuid const& guid : _echoes)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid); echo && echo->IsAlive())
                ++alive;
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] Echo of Jawae dies, {} of {} alive",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, alive, _echoes.size());
        if (!alive && _echoes.size() >= EchoCount)
            StartStageTwo();
    }

    void DoAction(int32 action) override
    {
        // An Echo of Jawae begins its Hungering Pyre.
        if (action == 1)
            Cast(SPELL_HUNGERING_PYRE, me, true);
    }

    // A player Essence Rend hit: its line (1287427) lasts 5 s, then the magic damage over time (1287434) lands.
    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _rended.push_back(guid);
        events.ScheduleEvent(EVENT_ESSENCE_REND_DEBUFF, 5s);
    }

    Position WellPosition() const { return me->GetHomePosition(); }

    void RaiseAmani()
    {
        // Two Restless Amani rise from the sarcophagi on the outer edge of the room, on opposite sides.
        float const angle = frand(0.0f, float(M_PI));
        for (float a : { angle, angle + float(M_PI) })
        {
            Position pos = WellPosition();
            pos.m_positionX += 30.0f * std::cos(a);
            pos.m_positionY += 30.0f * std::sin(a);
            me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
            CastAt(SPELL_RESTLESS_AMANI_SUMMON, pos, Trinity::StringFormat("wave {} rises", _amaniWave));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && _stage != STAGE_INTERMISSION)
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_IGNITION_PRECAST:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SOULCOIL_IGNITION_PRECAST, me, false);
                    events.ScheduleEvent(EVENT_IGNITION, 3s);
                    break;
                case EVENT_IGNITION:
                {
                    Cast(SPELL_SOULCOIL_IGNITION, me, true);
                    CastAt(SPELL_SOULCOIL_RITE, me->GetPosition(), "Soulcoil Ignition");
                    // Soulcoil Ignition to Soulcoil Ignition: 74.5 s, then 70.5 s.
                    Milliseconds const next = ++_ignitionCount == 1 ? 74500ms : 70500ms;
                    events.ScheduleEvent(EVENT_IGNITION_PRECAST, next - 3s);
                    break;
                }
                case EVENT_ESSENCE_REND:
                    Cast(SPELL_ESSENCE_REND, me, true);
                    events.ScheduleEvent(EVENT_ESSENCE_REND, _stage == STAGE_TWO ? 80s : 40s);
                    break;
                case EVENT_POSSESSION_BARRAGE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_POSSESSION_BARRAGE, me, true);
                    if (_stage == STAGE_TWO)
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, (_barrageCount++ % 2) ? 52s : 28s);
                    else
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 36s);
                    break;
                case EVENT_RESTLESS_AMANI:
                    Cast(SPELL_RESTLESS_AMANI, me, true);
                    ++_amaniWave;
                    // Three pairs rise 12.7, 13.9 and 15.2 s after Restless Amani.
                    events.ScheduleEvent(EVENT_AMANI_RISE, 12700ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 13900ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 15200ms);
                    events.ScheduleEvent(EVENT_RESTLESS_AMANI, _stage == STAGE_TWO ? 40s : 71s);
                    break;
                case EVENT_AMANI_RISE:
                    RaiseAmani();
                    break;
                case EVENT_RITUAL_CHANNEL:
                    // She retreats to the Soulcoil Well and channels while the Echoes of Jawae live.
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(0, WellPosition());
                    me->CastSpell(me, SPELL_RITUAL_OF_AWAKENING_AURA, Triggered());
                    CastAt(SPELL_SOULCOIL_RITE, me->GetPosition(), "Ritual of Awakening");
                    break;
                case EVENT_SOUL_TRANSFER:
                    for (uint32 i = 0; i < EchoCount; ++i)
                    {
                        // The Echoes stand on the floor at the rim of the well, on the side the raid enters from.
                        Position pos = WellPosition();
                        pos.m_positionX -= 14.0f;
                        pos.m_positionY += i ? -8.0f : 8.0f;
                        me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
                        // 1289902 cast at a dest summons no Echo on this server: the Echo is summoned directly.
                        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER_SUMMON, nullptr, "Echo of Jawae");
                        me->SummonCreature(NPC_ECHO_OF_JAWAE, pos, TEMPSUMMON_MANUAL_DESPAWN);
                    }
                    events.ScheduleEvent(EVENT_SECOND_ECHO, 31500ms);
                    break;
                case EVENT_SECOND_ECHO:
                    if (_echoes.size() >= 2)
                        if (Creature* echo = ObjectAccessor::GetCreature(*me, _echoes[1]); echo && echo->IsAlive())
                            echo->AI()->DoAction(0);
                    break;
                case EVENT_ESSENCE_REND_DEBUFF:
                    for (ObjectGuid const& guid : _rended)
                        if (Unit* target = ObjectAccessor::GetUnit(*me, guid); target && target->IsAlive())
                            Cast(SPELL_ESSENCE_REND_DEBUFF, target, true);
                    _rended.clear();
                    break;
                case EVENT_INVOKE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_INVOKE, me->GetVictim(), false);
                    events.ScheduleEvent(EVENT_INVOKE, (_invokeCount++ % 2) ? 32s : 48s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint8 _stage = STAGE_ONE;
    uint32 _ignitionCount = 0;
    uint32 _amaniWave = 0;
    uint32 _invokeCount = 0;
    uint32 _barrageCount = 0;
    std::vector<ObjectGuid> _echoes;
    std::vector<ObjectGuid> _rended;
};

// 261509 - Restless Amani: walks to the Soulcoil Well under Gravebound Advance; a spirit that reaches it feeds the
// Soulcoil Rite.
struct npc_venomous_abyss_restless_amani : public ScriptedAI
{
    npc_venomous_abyss_restless_amani(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature* boss = summoner->ToCreature();
        _well = boss ? boss->GetHomePosition() : me->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        LogAbility(me, DATA_NEKZALI, SPELL_GRAVEBOUND_ADVANCE, me);
        me->CastSpell(me, SPELL_GRAVEBOUND_ADVANCE, Triggered());
        DoZoneInCombat();
        me->SetWalk(true);
        me->GetMotionMaster()->MovePoint(1, _well);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1 || !me->IsAlive())
            return;

        LogAbility(me, DATA_NEKZALI, SPELL_SOULCOIL_RITE, nullptr, "reached the Soulcoil Well");
        me->CastSpell(me->GetPosition(), SPELL_SOULCOIL_RITE, Triggered());
        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    Position _well;
};

// 263050 - Echo of Jawae: Soul Transfer (15 s), then Hungering Pyre on a player.
struct npc_venomous_abyss_echo_of_jawae : public ScriptedAI
{
    npc_venomous_abyss_echo_of_jawae(Creature* creature) : ScriptedAI(creature) { }

    enum Events : uint32
    {
        EVENT_HUNGERING_PYRE = 1
    };

    void IsSummonedBy(WorldObject* summoner) override
    {
        _boss = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        DoZoneInCombat();
    }

    void DoAction(int32 /*action*/) override
    {
        if (_boss.IsEmpty())
            if (TempSummon const* summon = me->ToTempSummon())
                _boss = summon->GetSummonerGUID();
        Unit* boss = ObjectAccessor::GetUnit(*me, _boss);
        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER, boss);
        me->CastSpell(boss ? boss : me, SPELL_SOUL_TRANSFER, CastSpellExtraArgs());
        _events.ScheduleEvent(EVENT_HUNGERING_PYRE, 15s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() != EVENT_HUNGERING_PYRE)
            return;

        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true);
        if (!target)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 100.0f);
            if (!players.empty())
                target = Trinity::Containers::SelectRandomContainerElement(players);
        }
        if (Creature* boss = ObjectAccessor::GetCreature(*me, _boss))
            boss->AI()->DoAction(1);
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_MARK, target);
        me->CastSpell(target ? target : me, SPELL_HUNGERING_PYRE_MARK, Triggered());
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_CAST, target);
        if (target)
            me->CastSpell(target, SPELL_HUNGERING_PYRE_CAST, CastSpellExtraArgs());
    }

private:
    ObjectGuid _boss;
    EventMap _events;
};

// 258557 - Breath of Ula'tek, 258558 - Blood of Ula'tek (Entombed Sentinels, DungeonEncounter 3445), Normal abilities.
// Each stage lasts until Vitriolic Stasis (46.3 s into the first stage, 90 s into every later one); the 30 s stasis
// starts the next stage. Blood of Ula'tek goes berserk 600 s after the pull.
struct boss_entombed_sentinel : public VenomousAbyssBossAI
{
    boss_entombed_sentinel(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_EMPOWERING_SLAM = 1,
        EVENT_VENOM_COAGULATION,
        EVENT_TOXIC_DROPLETS,
        EVENT_BLOODVENOM_INJECTION,
        EVENT_UNSTABLE_MIASMA,
        EVENT_BLIGHTED_BLOOD,
        EVENT_VITRIOLIC_STASIS,
        EVENT_STASIS_END,
        EVENT_BERSERK
    };

    bool IsBlood() const { return me->GetEntry() == BOSS_BLOOD_OF_ULATEK; }

    void Reset() override
    {
        _Reset();
        _stage = 1;
        _berserk.Reset();
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        ScheduleStage();
        if (IsBlood())
            _berserk.ScheduleEvent(EVENT_BERSERK, 600s);
    }

    void ScheduleStage()
    {
        bool const first = _stage == 1;
        if (IsBlood())
        {
            events.ScheduleEvent(EVENT_BLOODVENOM_INJECTION, first ? 6700ms : 6100ms);
            events.ScheduleEvent(EVENT_UNSTABLE_MIASMA, first ? 16900ms : 15900ms);
            events.ScheduleEvent(EVENT_BLIGHTED_BLOOD, first ? 41s : 40s);
        }
        else
        {
            events.ScheduleEvent(EVENT_EMPOWERING_SLAM, first ? 4800ms : 3800ms);
            events.ScheduleEvent(EVENT_VENOM_COAGULATION, first ? 10800ms : 9800ms);
            events.ScheduleEvent(EVENT_TOXIC_DROPLETS, first ? 13200ms : 12200ms);
        }
        events.ScheduleEvent(EVENT_VITRIOLIC_STASIS, first ? 46300ms : 90s);
    }

    void UpdateAI(uint32 diff) override
    {
        // The timeline runs for as long as the encounter does, also while the Sentinel has no victim to melee.
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        if (!_stalled && !me->GetVictim())
        {
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3445 t={:.1f}s] {} ({}) has no victim while engaged",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ENTOMBED_SENTINELS) / 1000.0f, me->GetName(), me->GetEntry());
            _stalled = true;
        }
        else if (me->GetVictim())
            _stalled = false;

        _berserk.Update(diff);
        if (_berserk.ExecuteEvent() == EVENT_BERSERK)
            Cast(SPELL_BERSERK, me, true);

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId != EVENT_VITRIOLIC_STASIS && eventId != EVENT_STASIS_END && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_EMPOWERING_SLAM:
                    Cast(SPELL_EMPOWERING_SLAM, TankTarget(), false);
                    events.ScheduleEvent(EVENT_EMPOWERING_SLAM, 21900ms);
                    break;
                case EVENT_VENOM_COAGULATION:
                    Cast(SPELL_VENOM_COAGULATION, me, false);
                    events.ScheduleEvent(EVENT_VENOM_COAGULATION, 52200ms);
                    break;
                case EVENT_TOXIC_DROPLETS:
                    Cast(SPELL_TOXIC_DROPLETS, me, false);
                    events.ScheduleEvent(EVENT_TOXIC_DROPLETS, 32800ms);
                    break;
                case EVENT_BLOODVENOM_INJECTION:
                    Cast(SPELL_BLOODVENOM_INJECTION, TankTarget(), false);
                    events.ScheduleEvent(EVENT_BLOODVENOM_INJECTION, 21900ms);
                    break;
                case EVENT_UNSTABLE_MIASMA:
                    Cast(SPELL_UNSTABLE_MIASMA, me, false);
                    events.ScheduleEvent(EVENT_UNSTABLE_MIASMA, 41200ms);
                    break;
                case EVENT_BLIGHTED_BLOOD:
                    Cast(SPELL_BLIGHTED_BLOOD, me, false);
                    break;
                case EVENT_VITRIOLIC_STASIS:
                    events.Reset();
                    me->InterruptNonMeleeSpells(false);
                    Cast(IsBlood() ? SPELL_VITRIOLIC_STASIS_BLOOD : SPELL_VITRIOLIC_STASIS_BREATH, me, true,
                        Trinity::StringFormat("stage {} ends", _stage));
                    events.ScheduleEvent(EVENT_STASIS_END, 30s);
                    break;
                case EVENT_STASIS_END:
                    ++_stage;
                    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3445 t={:.1f}s] {} ({}) stage {} begins",
                        instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ENTOMBED_SENTINELS) / 1000.0f, me->GetName(), me->GetEntry(), _stage);
                    ScheduleStage();
                    break;
                default:
                    break;
            }
        }
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

private:
    uint32 _stage = 1;
    bool _stalled = false;
    EventMap _berserk;
};

// 260766 - Venom Coagulation: forms where Venom Coagulation lands and fights; 5.8 s later its periodic aura starts.
struct npc_venomous_abyss_venom_coagulation : public ScriptedAI
{
    npc_venomous_abyss_venom_coagulation(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        _scheduled = true;
        _timer = 5800;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_scheduled)
        {
            if (_timer <= diff)
            {
                _scheduled = false;
                LogAbility(me, DATA_ENTOMBED_SENTINELS, SPELL_VENOM_COAGULATION_AURA, me);
                me->CastSpell(me, SPELL_VENOM_COAGULATION_AURA, Triggered());
            }
            else
                _timer -= diff;
        }
        ScriptedAI::UpdateAI(diff);
    }

private:
    bool _scheduled = false;
    uint32 _timer = 0;
};

// 1285681 - Soulcoil Ignition, 1290003 - Uncoiling: the periodic dummy is the raid damage around the caster.
template <uint32 DamageSpell>
class spell_venomous_abyss_periodic_raid_damage : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster->GetPosition(), DamageSpell, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_venomous_abyss_periodic_raid_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1287426 - Essence Rend: each player hit carries the 5 s line (1287427); 1287427 is a single-target aura, so the boss
// AI lands the damage over time on every hit player when the 5 s are over.
class spell_nekzali_essence_rend : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_ESSENCE_REND_LINE, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ESSENCE_REND_LINE, Triggered());
        if (Creature* boss = GetCaster()->ToCreature())
            boss->AI()->SetGUID(GetHitUnit()->GetGUID(), 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_essence_rend::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1292036 - Possession Barrage: the player hit is the target of the 6 s barrage cast (1284103).
class spell_nekzali_possession_barrage : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_POSSESSION_BARRAGE_CAST, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_POSSESSION_BARRAGE_CAST, CastSpellExtraArgs());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_possession_barrage::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1284103 - Possession Barrage: every 500 ms a barrage (1292034) lands at the target.
class spell_nekzali_possession_barrage_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_POSSESSION_BARRAGE_BOLT, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_possession_barrage_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1292034 - Possession Barrage (the bolt): the area is the impact point (5 yd), not the 300 yd of the spell radius.
class spell_nekzali_possession_barrage_bolt : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest)
            return;
        targets.remove_if([dest](WorldObject const* target) { return target->GetExactDist2d(dest) > 5.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_possession_barrage_bolt::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_possession_barrage_bolt::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1284110 - Hollowing Strikes: Nek'zali's melee swings stack 1284109 on her target.
class spell_nekzali_hollowing_strikes : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target)
            return;
        LogAbility(GetTarget(), DATA_NEKZALI, SPELL_HOLLOWING_STRIKES, target);
        GetTarget()->CastSpell(target, SPELL_HOLLOWING_STRIKES, Triggered());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_nekzali_hollowing_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1299673 - Invoke: the completed cast feeds the Soulcoil Rite.
class spell_nekzali_invoke : public SpellScript
{
    void HandleAfterCast()
    {
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_SOULCOIL_RITE, nullptr, "Invoke completes");
        GetCaster()->CastSpell(GetCaster()->GetPosition(), SPELL_SOULCOIL_RITE, Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nekzali_invoke::HandleAfterCast);
    }
};

// 1289855 - Hungering Pyre: the damage is split among the players within 10 yd; fewer than three soakers each take
// Slithering Flame.
class spell_nekzali_hungering_pyre : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _soakers = targets.size();
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Hungering Pyre soaked by {} player(s)", _soakers);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_soakers < 3)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_SLITHERING_FLAME, Triggered());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_hungering_pyre::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_hungering_pyre::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    std::size_t _soakers = 0;
};

// 1284251 - Venom Coagulation: a Venom Coagulation forms at the player hit.
class spell_sentinels_venom_coagulation : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        LogAbility(GetCaster(), DATA_ENTOMBED_SENTINELS, SPELL_VENOM_COAGULATION, target, "Venom Coagulation forms");
        GetCaster()->SummonCreature(NPC_VENOM_COAGULATION, target->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sentinels_venom_coagulation::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1284483 - Blighted Blood, 1288232 - Unstable Miasma, 1284487 - Bloodvenom Injection: the player hit takes the debuff.
template <uint32 Debuff, SpellEffects Effect>
class spell_sentinels_apply_debuff : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_ENTOMBED_SENTINELS, Debuff, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), Debuff, Triggered());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sentinels_apply_debuff::HandleHit, EFFECT_0, Effect);
    }
};

// 1288260 - Unstable Miasma: when it expires the players within 8 yd of the bearer take Clinging Murk.
class spell_sentinels_unstable_miasma_debuff : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::list<Player*> players;
        GetTarget()->GetPlayerListInGrid(players, 8.0f);
        LogAbility(caster, DATA_ENTOMBED_SENTINELS, SPELL_CLINGING_MURK, GetTarget(), Trinity::StringFormat("{} player(s) within 8 yd", players.size()));
        for (Player* player : players)
            if (player->IsAlive())
                caster->CastSpell(player, SPELL_CLINGING_MURK, Triggered());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sentinels_unstable_miasma_debuff::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_the_venomous_abyss()
{
    RegisterTheVenomousAbyssCreatureAI(boss_the_venomous_abyss);
    RegisterTheVenomousAbyssCreatureAI(boss_nekzali_the_soulcoiler);
    RegisterTheVenomousAbyssCreatureAI(boss_entombed_sentinel);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_restless_amani);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_echo_of_jawae);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_venom_coagulation);

    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_raid_damage<SPELL_SOULCOIL_IGNITION_DAMAGE>, "spell_nekzali_soulcoil_ignition");
    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_raid_damage<SPELL_UNCOILING_DAMAGE>, "spell_nekzali_uncoiling");
    RegisterSpellScript(spell_nekzali_essence_rend);
    RegisterSpellScript(spell_nekzali_possession_barrage);
    RegisterSpellScript(spell_nekzali_possession_barrage_aura);
    RegisterSpellScript(spell_nekzali_possession_barrage_bolt);
    RegisterSpellScript(spell_nekzali_hollowing_strikes);
    RegisterSpellScript(spell_nekzali_invoke);
    RegisterSpellScript(spell_nekzali_hungering_pyre);
    RegisterSpellScript(spell_sentinels_venom_coagulation);
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_BLIGHTED_BLOOD_DEBUFF, SPELL_EFFECT_DUMMY>), "spell_sentinels_blighted_blood");
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_UNSTABLE_MIASMA_DEBUFF, SPELL_EFFECT_DUMMY>), "spell_sentinels_unstable_miasma");
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_BLOODVENOM_INJECTION_DOT, SPELL_EFFECT_SCHOOL_DAMAGE>), "spell_sentinels_bloodvenom_injection");
    RegisterSpellScript(spell_sentinels_unstable_miasma_debuff);
}
