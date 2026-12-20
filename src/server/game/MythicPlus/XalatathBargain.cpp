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

#include "XalatathBargain.h"
#include "ChallengeModeRun.h"
#include "CombatManager.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fmt/ranges.h>

namespace
{
constexpr uint32 NPC_XALATATH = 236933;
constexpr uint32 NPC_DEVOURING_RIFT = 257810;

// Every bargain is cast after 60 s of party combat, the interval of Xal'atath's Bargain: Pulsar.
constexpr uint32 BARGAIN_INTERVAL_MS = 60 * IN_MILLISECONDS;

// Ascendant: 10 orbs around the party (retail fact), two at a time one second apart (the retail logs' Cosmic Ascension
// begincasts of a wave: offsets 0, 0, 1, 1, 2, 2, 3, 3, 4, 4 s). The ring radius and the Unstable Power absorb (the orb's
// scaled max health: the spell's DB2 base points are 1) are not published; one Incapacitating Roar (10 yd round the druid)
// removes a whole wave's Unstable Power in the retail log, so the ring lies inside 10 yd of the party.
constexpr uint32 ASCENDANT_ORB_COUNT = 10;
constexpr uint32 ASCENDANT_ORBS_PER_STEP = 2;
constexpr uint32 ASCENDANT_STEP_MS = 1000;
constexpr float  ASCENDANT_ORB_RADIUS = 7.0f;
constexpr double ASCENDANT_SHIELD_PCT_OF_HEALTH = 100.0;
// a cast that neither finished nor failed (a cast that could not start) resolves this long after its DB2 cast time
constexpr uint32 ASCENDANT_CAST_GRACE_MS = 1000;

// Voidbound: [DNT]Shield 462662 has DB2 base points 1, so the absorb is the emissary's scaled max health (not published).
// Dark Prayer's cast time is 18 s in DB2 (SpellCastTimes 298; the guides say 15 s): the run's timer, not the cast, decides
// the outcome, so the prayer cannot be interrupted. Xal'atath's Gift 1221061 gets up to 50% damage done and up to -100% damage
// taken scaled by the fraction of the shield left (its DB2 base points are 0).
constexpr double VOIDBOUND_SHIELD_PCT_OF_HEALTH = 100.0;
constexpr double VOIDBOUND_GIFT_DAMAGE_DONE_MAX = 50.0;
constexpr double VOIDBOUND_GIFT_DAMAGE_TAKEN_MAX = -100.0;

// Devour: Devouring Rift effect 0 is 47.25 = percent of the player's max health absorbed from healing; effect 1 (an area
// trigger) is not applied. The rift lasts its DB2 duration (SpellDuration 8, 15 s) and runs out through its own aura expiry. The
// run reads the rift once per map update, after the aura's own update: a rift gone at or after its expiry less the margin ran
// out (failure), a rift gone earlier was dispelled or healed through (success).
constexpr double DEVOUR_HEAL_ABSORB_PCT = 47.25;
constexpr uint32 DEVOUR_EXPIRY_MARGIN_MS = 250;

uint32 GetCastTimeMs(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    return spellInfo ? spellInfo->CalcCastTime() : 0;
}

uint32 GetDurationMs(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    return spellInfo ? uint32(std::max(spellInfo->GetMaxDuration(), 0)) : 0;
}

// an aura with the given amounts (the DB2 amounts are percentages or placeholders that the bargain sizes at apply)
Aura* ApplyAuraWithAmounts(Unit* target, Unit* caster, uint32 spellId, uint32 effMask, double const* amounts)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo)
        return nullptr;

    Map* map = target->GetMap();
    ObjectGuid castId = ObjectGuid::Create<HighGuid::Cast>(SPELL_CAST_SOURCE_NORMAL, map->GetId(), spellId, map->GenerateLowGuid<HighGuid::Cast>());
    AuraCreateInfo createInfo(castId, spellInfo, map->GetDifficultyID(), effMask, target);
    createInfo.SetCaster(caster ? caster : target);
    createInfo.SetBaseAmount(amounts);
    Aura* aura = Aura::TryRefreshStackOrCreate(createInfo);
    if (aura)
        aura->ApplyForTargets();
    return aura;
}

int64 GetAuraAmount(Unit const* unit, uint32 spellId, SpellEffIndex effIndex)
{
    if (AuraEffect const* effect = unit->GetAuraEffect(spellId, effIndex))
        return int64(effect->GetAmount());
    return 0;
}

bool IsBargainCreature(Creature const* creature)
{
    switch (creature->GetEntry())
    {
        case NPC_XALATATH:
        case NPC_ORB_OF_ASCENDANCE:
        case NPC_VOIDBOUND_EMISSARY:
        case NPC_DEVOURING_RIFT:
            return true;
        default:
            return false;
    }
}

// An orb or an emissary: no melee, no evade (an evade would strip its shield), records the end of its cast.
class XalatathBargainCreatureAI : public CreatureAI
{
public:
    // the creature templates carry no script: the AI takes the script id of NullCreatureAI
    XalatathBargainCreatureAI(Creature* creature, uint32 watchedSpell)
        : CreatureAI(creature, sObjectMgr->GetScriptId("NullCreatureAI", false)), WatchedSpell(watchedSpell) { }

    void UpdateAI(uint32 /*diff*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }
    void AttackStart(Unit* /*victim*/) override { }
    void MoveInLineOfSight(Unit* /*who*/) override { }
    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == WatchedSpell)
            CastFinished = true;
    }
    void OnSpellFailed(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == WatchedSpell)
            CastFailed = true;
    }

    uint32 WatchedSpell;
    bool CastFinished = false;
    bool CastFailed = false;
};

XalatathBargainCreatureAI* GetBargainAI(Creature* creature)
{
    return creature && creature->IsAIEnabled() ? dynamic_cast<XalatathBargainCreatureAI*>(creature->AI()) : nullptr;
}

// ----- Ascendant -----------------------------------------------------------------------------------------------------------

class XalatathBargainAscendant final : public XalatathBargain
{
public:
    XalatathBargainAscendant(ChallengeModeRun const* run, InstanceMap* map)
        : XalatathBargain(run, map, KEYSTONE_AFFIX_XALATATHS_BARGAIN_ASCENDANT, "Ascendant", SPELL_BARGAIN_ASCENDANT) { }

    bool HasActive() const override { return !_orbs.empty() || _wave.Left > 0; }

    std::string Stage(Player* /*player*/, bool succeed) override
    {
        if (_orbs.empty())
            return "no Orb of Ascendance";
        if (!succeed)
            return Trinity::StringFormat("{} Orb(s) of Ascendance left to finish Cosmic Ascension {}", _orbs.size(), SPELL_COSMIC_ASCENSION_CAST);

        // one orb's cast is interrupted, another orb's Unstable Power is dispelled: the orbs' own update resolves both
        std::vector<std::string> staged;
        bool interrupted = false;
        bool dispelled = false;
        for (Orb const& orb : _orbs)
        {
            Creature* creature = _map->GetCreature(orb.Guid);
            if (!creature)
                continue;
            if (!interrupted && creature->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            {
                creature->InterruptSpell(CURRENT_GENERIC_SPELL);
                staged.push_back(Trinity::StringFormat("interrupted {}", orb.Guid.ToString()));
                interrupted = true;
            }
            else if (!dispelled && creature->HasAura(SPELL_UNSTABLE_POWER))
            {
                creature->RemoveAurasDueToSpell(SPELL_UNSTABLE_POWER, ObjectGuid::Empty, 0, AURA_REMOVE_BY_ENEMY_SPELL);
                staged.push_back(Trinity::StringFormat("dispelled Unstable Power on {}", orb.Guid.ToString()));
                dispelled = true;
            }
        }
        return staged.empty() ? std::string("no orb to answer") : fmt::format("{}", fmt::join(staged, ", "));
    }

protected:
    void OnCastComplete(Creature* /*xalatath*/, Player* fighter) override
    {
        // The ring lies round the party's tank: the retail log's waves removed whole by the tank's Incapacitating Roar (10 yd
        // round the druid) while the other members stood 20-38 yd off the party's centre.
        Player* const centre = FindTank(fighter);
        _wave = Wave();
        _wave.Fighter = centre->GetGUID();
        _wave.FighterName = centre->GetName();
        for (uint32 i = 0; i < ASCENDANT_ORB_COUNT; ++i)
        {
            Position pos = centre->GetPosition();
            centre->MovePositionToFirstCollision(pos, ASCENDANT_ORB_RADIUS, float(2 * M_PI) * i / ASCENDANT_ORB_COUNT);
            _wave.Spots.push_back(pos);
        }
        _wave.Left = ASCENDANT_ORB_COUNT;
        _wave.NextMs = GameTime::GetGameTimeMS();
        _wave.StartMs = _wave.NextMs;
        SummonDueOrbs(fighter);
    }

    // The wave's orbs that are due: two a step, each on its spot of the ring laid round the tank when the bargain's cast
    // completed.
    void SummonDueOrbs(Player* fighter)
    {
        uint32 const now = GameTime::GetGameTimeMS();
        if (!_wave.Left || int32(now - _wave.NextMs) < 0)
            return;
        uint32 const castMs = GetCastTimeMs(SPELL_COSMIC_ASCENSION_CAST);
        for (uint32 n = 0; n < ASCENDANT_ORBS_PER_STEP && _wave.Left; ++n)
        {
            uint32 const i = ASCENDANT_ORB_COUNT - _wave.Left;
            --_wave.Left;
            Position const pos = _wave.Spots[i];
            Player* levelSource = fighter;
            if (!levelSource)
                _map->DoOnPlayers([&levelSource](Player* player)
                {
                    if (!levelSource && player->IsAlive() && !player->IsGameMaster())
                        levelSource = player;
                });
            if (!levelSource)
                continue;
            Creature* orb = SummonBargainCreature(NPC_ORB_OF_ASCENDANCE, pos, levelSource);
            if (!orb)
                continue;

            orb->AIM_Initialize(new XalatathBargainCreatureAI(orb, SPELL_COSMIC_ASCENSION_CAST));
            std::array<double, MAX_SPELL_EFFECTS> amounts = { };
            amounts[EFFECT_0] = std::round(orb->CountPctFromMaxHealth(ASCENDANT_SHIELD_PCT_OF_HEALTH));
            amounts[EFFECT_2] = -100;
            ApplyAuraWithAmounts(orb, orb, SPELL_UNSTABLE_POWER, (1 << EFFECT_0) | (1 << EFFECT_2), amounts.data());
            _wave.Shield = GetAuraAmount(orb, SPELL_UNSTABLE_POWER, EFFECT_0);
            _wave.Level = orb->GetLevel();
            _wave.MaxHealth = orb->GetMaxHealth();

            SpellCastResult result = orb->CastSpell(orb, SPELL_COSMIC_ASCENSION_CAST, CastSpellExtraArgs());
            _wave.Results.push_back(Trinity::StringFormat("{}", uint32(result)));
            _orbs.push_back({ orb->GetGUID(), now + castMs + ASCENDANT_CAST_GRACE_MS });
            ++_wave.Summoned;
        }
        _wave.NextMs += ASCENDANT_STEP_MS;
        if (_wave.Left)
            return;
        TC_LOG_INFO("server.mythicplus", "{}: {} Orb of Ascendance ({}) summoned around {} over {} ms ({} a step, {} ms apart): level {}, max health {}, "
            "Unstable Power {} absorb {}, Cosmic Ascension {} cast {} ms, cast results {}", Prefix(), _wave.Summoned, NPC_ORB_OF_ASCENDANCE, _wave.FighterName,
            now - _wave.StartMs, ASCENDANT_ORBS_PER_STEP, ASCENDANT_STEP_MS, _wave.Level, _wave.MaxHealth, SPELL_UNSTABLE_POWER, _wave.Shield,
            SPELL_COSMIC_ASCENSION_CAST, castMs, fmt::format("{}", fmt::join(_wave.Results, " ")));
    }

    void UpdateActive(uint32 /*diff*/) override
    {
        if (_wave.Left)
            SummonDueOrbs(ObjectAccessor::GetPlayer(_map, _wave.Fighter));
        uint32 now = GameTime::GetGameTimeMS();
        for (std::size_t i = 0; i < _orbs.size();)
        {
            Orb const orb = _orbs[i];
            Creature* creature = _map->GetCreature(orb.Guid);
            XalatathBargainCreatureAI const* ai = GetBargainAI(creature);
            char const* destroyed = nullptr;
            if (!creature)
            {
                TC_LOG_INFO("server.mythicplus", "{}: Orb of Ascendance {} dropped: the orb is gone", Prefix(), orb.Guid.ToString());
                _orbs.erase(_orbs.begin() + i);
                continue;
            }
            if (ai && ai->CastFailed)
                destroyed = "Cosmic Ascension interrupted";
            else if (!creature->IsAlive())
                destroyed = "killed";
            else if (!creature->HasAura(SPELL_UNSTABLE_POWER))
                destroyed = "Unstable Power removed";

            if (destroyed)
            {
                _orbs.erase(_orbs.begin() + i);
                std::string buffed = BuffPlayers(SPELL_COSMIC_ASCENSION);
                TC_LOG_INFO("server.mythicplus", "{}: success: Orb of Ascendance {} destroyed ({}), {} orb(s) left: Cosmic Ascension {} on {}", Prefix(),
                    orb.Guid.ToString(), destroyed, _orbs.size(), SPELL_COSMIC_ASCENSION, buffed);
                creature->DespawnOrUnsummon();
                continue;
            }

            if ((ai && ai->CastFinished) || int32(now - orb.ResolveMs) >= 0)
            {
                _orbs.erase(_orbs.begin() + i);
                std::string gifted = GiftCreatures(SPELL_XALATATHS_GIFT_ASCENDANT, nullptr, 0);
                TC_LOG_INFO("server.mythicplus", "{}: failure: Orb of Ascendance {} finished Cosmic Ascension {}{}, {} orb(s) left: Xal'atath's Gift {} on {}", Prefix(),
                    orb.Guid.ToString(), SPELL_COSMIC_ASCENSION_CAST, ai && ai->CastFinished ? "" : " (cast timer)", _orbs.size(), SPELL_XALATATHS_GIFT_ASCENDANT, gifted);
                creature->DespawnOrUnsummon();
                continue;
            }
            ++i;
        }
    }

    std::string DespawnActive() override
    {
        uint32 count = 0;
        for (Orb const& orb : _orbs)
            if (Creature* creature = _map->GetCreature(orb.Guid))
            {
                creature->DespawnOrUnsummon();
                ++count;
            }
        _orbs.clear();
        _wave = Wave();
        return Trinity::StringFormat("{} Orb(s) of Ascendance", count);
    }

    std::string DescribeActive() const override { return Trinity::StringFormat("{} Orb(s) of Ascendance", _orbs.size()); }

private:
    struct Orb
    {
        ObjectGuid Guid;
        uint32 ResolveMs;
    };
    std::vector<Orb> _orbs;
    // The wave being summoned: the orbs still to come and when the next step is due.
    struct Wave
    {
        ObjectGuid Fighter;
        std::string FighterName;
        std::vector<Position> Spots;    // the ring round the tank at the cast, one spot per orb
        uint32 Left = 0;
        uint32 NextMs = 0;
        uint32 StartMs = 0;
        uint32 Summoned = 0;
        uint8 Level = 0;
        uint64 MaxHealth = 0;
        int64 Shield = 0;
        std::vector<std::string> Results;
    };
    Wave _wave;
};

// ----- Voidbound -----------------------------------------------------------------------------------------------------------

class XalatathBargainVoidbound final : public XalatathBargain
{
public:
    XalatathBargainVoidbound(ChallengeModeRun const* run, InstanceMap* map)
        : XalatathBargain(run, map, KEYSTONE_AFFIX_XALATATHS_BARGAIN_VOIDBOUND, "Voidbound", SPELL_BARGAIN_VOIDBOUND) { }

    bool HasActive() const override { return !_emissaries.empty(); }

    std::string Stage(Player* player, bool succeed) override
    {
        if (_emissaries.empty())
            return "no Voidbound Emissary";
        if (!succeed)
            return Trinity::StringFormat("{} Voidbound Emissary left to finish Dark Prayer {}", _emissaries.size(), SPELL_DARK_PRAYER);

        // the emissary dies: its own update gives the players Voidbinding
        Creature* emissary = _map->GetCreature(_emissaries.front().Guid);
        if (!emissary || !emissary->IsAlive())
            return "the emissary is not alive";
        Unit::Kill(player, emissary);
        return Trinity::StringFormat("{} killed Voidbound Emissary {}", player->GetName(), emissary->GetGUID().ToString());
    }

protected:
    void OnCastComplete(Creature* /*xalatath*/, Player* fighter) override
    {
        // the emissary follows the party's tank, else the fighter
        Player* const tank = FindTank(fighter);

        Position pos = tank->GetPosition();
        tank->MovePositionToFirstCollision(pos, 4.0f, float(M_PI) / 2);
        Creature* emissary = SummonBargainCreature(NPC_VOIDBOUND_EMISSARY, pos, tank);
        if (!emissary)
            return;

        emissary->AIM_Initialize(new XalatathBargainCreatureAI(emissary, SPELL_DARK_PRAYER));
        std::array<double, MAX_SPELL_EFFECTS> amounts = { };
        amounts[EFFECT_0] = std::round(emissary->CountPctFromMaxHealth(VOIDBOUND_SHIELD_PCT_OF_HEALTH));
        ApplyAuraWithAmounts(emissary, emissary, SPELL_VOIDBOUND_SHIELD, 1 << EFFECT_0, amounts.data());
        int64 shield = GetAuraAmount(emissary, SPELL_VOIDBOUND_SHIELD, EFFECT_0);
        emissary->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_INTERRUPT_CAST, true);
        emissary->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, true);
        emissary->GetMotionMaster()->MoveFollow(tank, 3.0f);

        uint32 prayerMs = GetCastTimeMs(SPELL_DARK_PRAYER);
        SpellCastResult result = emissary->CastSpell(emissary, SPELL_DARK_PRAYER, CastSpellExtraArgs());
        _emissaries.push_back({ emissary->GetGUID(), tank->GetGUID(), GameTime::GetGameTimeMS() + prayerMs, shield });

        TC_LOG_INFO("server.mythicplus", "{}: Voidbound Emissary ({}) {} summoned following {}: level {}, max health {}, [DNT]Shield {} absorb {}, Dark Prayer {} "
            "cast {} ms, cast result {}", Prefix(), NPC_VOIDBOUND_EMISSARY, emissary->GetGUID().ToString(), tank->GetName(), emissary->GetLevel(),
            emissary->GetMaxHealth(), SPELL_VOIDBOUND_SHIELD, shield, SPELL_DARK_PRAYER, prayerMs, uint32(result));
    }

    void UpdateActive(uint32 /*diff*/) override
    {
        uint32 now = GameTime::GetGameTimeMS();
        for (std::size_t i = 0; i < _emissaries.size();)
        {
            Emissary const emissary = _emissaries[i];
            Creature* creature = _map->GetCreature(emissary.Guid);
            if (!creature)
            {
                TC_LOG_INFO("server.mythicplus", "{}: Voidbound Emissary {} dropped: the emissary is gone", Prefix(), emissary.Guid.ToString());
                _emissaries.erase(_emissaries.begin() + i);
                continue;
            }

            if (!creature->IsAlive())
            {
                _emissaries.erase(_emissaries.begin() + i);
                std::string buffed = BuffPlayers(SPELL_VOIDBINDING);
                TC_LOG_INFO("server.mythicplus", "{}: success: Voidbound Emissary {} killed {} ms before Dark Prayer finished: Voidbinding {} on {}", Prefix(),
                    emissary.Guid.ToString(), int32(emissary.PrayerEndMs - now), SPELL_VOIDBINDING, buffed);
                creature->DespawnOrUnsummon(3s);
                continue;
            }

            if (int32(now - emissary.PrayerEndMs) >= 0)
            {
                _emissaries.erase(_emissaries.begin() + i);
                int64 shieldLeft = GetAuraAmount(creature, SPELL_VOIDBOUND_SHIELD, EFFECT_0);
                double fraction = emissary.Shield > 0 ? std::clamp(double(shieldLeft) / double(emissary.Shield), 0.0, 1.0) : 0.0;
                std::array<double, MAX_SPELL_EFFECTS> amounts = { };
                amounts[EFFECT_0] = std::round(VOIDBOUND_GIFT_DAMAGE_DONE_MAX * fraction);
                amounts[EFFECT_1] = std::round(VOIDBOUND_GIFT_DAMAGE_TAKEN_MAX * fraction);
                std::string gifted = GiftCreatures(SPELL_XALATATHS_GIFT_VOIDBOUND, amounts.data(), (1 << EFFECT_0) | (1 << EFFECT_1));
                TC_LOG_INFO("server.mythicplus", "{}: failure: Voidbound Emissary {} finished Dark Prayer {} with shield {} of {} ({:.0f}%): Xal'atath's Gift {} "
                    "({:+.0f}% damage done, {:+.0f}% damage taken) on {}", Prefix(), emissary.Guid.ToString(), SPELL_DARK_PRAYER, shieldLeft, emissary.Shield,
                    fraction * 100.0, SPELL_XALATATHS_GIFT_VOIDBOUND, amounts[EFFECT_0], amounts[EFFECT_1], gifted);
                creature->DespawnOrUnsummon();
                continue;
            }
            ++i;
        }
    }

    std::string DespawnActive() override
    {
        uint32 count = 0;
        for (Emissary const& emissary : _emissaries)
            if (Creature* creature = _map->GetCreature(emissary.Guid))
            {
                creature->DespawnOrUnsummon();
                ++count;
            }
        _emissaries.clear();
        return Trinity::StringFormat("{} Voidbound Emissary", count);
    }

    std::string DescribeActive() const override { return Trinity::StringFormat("{} Voidbound Emissary", _emissaries.size()); }

private:
    struct Emissary
    {
        ObjectGuid Guid;
        ObjectGuid Tank;
        uint32 PrayerEndMs;
        int64 Shield;
    };
    std::vector<Emissary> _emissaries;
};

// ----- Devour --------------------------------------------------------------------------------------------------------------

class XalatathBargainDevour final : public XalatathBargain
{
public:
    XalatathBargainDevour(ChallengeModeRun const* run, InstanceMap* map)
        : XalatathBargain(run, map, KEYSTONE_AFFIX_XALATATHS_BARGAIN_DEVOUR, "Devour", SPELL_BARGAIN_DEVOUR) { }

    bool HasActive() const override { return !_rifts.empty(); }

    std::string Stage(Player* /*player*/, bool succeed) override
    {
        if (_rifts.empty())
            return "no Devouring Rift";
        if (!succeed)
            return Trinity::StringFormat("{} Devouring Rift(s) left to run out", _rifts.size());

        // one rift is dispelled, another is healed through its heal absorb: the rifts' own update resolves both
        std::vector<std::string> staged;
        bool dispelled = false;
        bool healed = false;
        for (Rift const& rift : _rifts)
        {
            Player* player = ObjectAccessor::GetPlayer(_map, rift.Player);
            if (!player || !player->HasAura(SPELL_DEVOURING_RIFT))
                continue;
            if (!dispelled)
            {
                player->RemoveAurasDueToSpell(SPELL_DEVOURING_RIFT, ObjectGuid::Empty, 0, AURA_REMOVE_BY_ENEMY_SPELL);
                staged.push_back(Trinity::StringFormat("dispelled the rift on {}", player->GetName()));
                dispelled = true;
            }
            else if (!healed)
            {
                int64 absorb = GetAuraAmount(player, SPELL_DEVOURING_RIFT, EFFECT_0);
                HealInfo healInfo(player, player, uint32(std::max<int64>(absorb, 0) + 1), sSpellMgr->GetSpellInfo(SPELL_RIFT_ESSENCE, DIFFICULTY_NONE), SPELL_SCHOOL_MASK_HOLY);
                player->HealBySpell(healInfo);
                staged.push_back(Trinity::StringFormat("healed {} for {} through a heal absorb of {} ({} absorbed)", player->GetName(), healInfo.GetHeal(), absorb,
                    healInfo.GetAbsorb()));
                healed = true;
            }
        }
        return staged.empty() ? std::string("no rift to answer") : fmt::format("{}", fmt::join(staged, ", "));
    }

protected:
    void OnCastComplete(Creature* xalatath, Player* /*fighter*/) override
    {
        uint32 now = GameTime::GetGameTimeMS();
        uint32 durationMs = GetDurationMs(SPELL_DEVOURING_RIFT);
        std::vector<std::string> applied;
        for (Player* player : GetPlayers())
        {
            std::array<double, MAX_SPELL_EFFECTS> amounts = { };
            amounts[EFFECT_0] = std::round(player->CountPctFromMaxHealth(DEVOUR_HEAL_ABSORB_PCT));
            amounts[EFFECT_2] = 1;
            amounts[EFFECT_3] = -10;
            Aura* aura = ApplyAuraWithAmounts(player, xalatath, SPELL_DEVOURING_RIFT, (1 << EFFECT_0) | (1 << EFFECT_2) | (1 << EFFECT_3), amounts.data());
            if (!aura)
            {
                TC_LOG_ERROR("server.mythicplus", "{}: Devouring Rift {} could not be applied to {}", Prefix(), SPELL_DEVOURING_RIFT, player->GetName());
                continue;
            }
            int64 absorb = GetAuraAmount(player, SPELL_DEVOURING_RIFT, EFFECT_0);
            _rifts.push_back({ player->GetGUID(), now + uint32(aura->GetDuration()), absorb });
            applied.push_back(Trinity::StringFormat("{} (heal absorb {})", player->GetName(), absorb));
        }

        TC_LOG_INFO("server.mythicplus", "{}: Devouring Rift {} on {} player(s) for {} ms: {}", Prefix(), SPELL_DEVOURING_RIFT, applied.size(), durationMs,
            fmt::format("{}", fmt::join(applied, ", ")));
    }

    void UpdateActive(uint32 /*diff*/) override
    {
        uint32 now = GameTime::GetGameTimeMS();
        for (std::size_t i = 0; i < _rifts.size();)
        {
            Rift& rift = _rifts[i];
            Player* player = ObjectAccessor::GetPlayer(_map, rift.Player);
            if (!player || !player->IsAlive())
            {
                TC_LOG_INFO("server.mythicplus", "{}: Devouring Rift on {} dropped: {}", Prefix(), rift.Player.ToString(), !player ? "the player left" : "the player died");
                if (player)
                    player->RemoveAurasDueToSpell(SPELL_DEVOURING_RIFT);
                _rifts.erase(_rifts.begin() + i);
                continue;
            }

            if (!player->HasAura(SPELL_DEVOURING_RIFT))
            {
                Rift const removed = rift;
                _rifts.erase(_rifts.begin() + i);
                int32 leftMs = int32(removed.ExpireMs - now);
                if (leftMs <= int32(DEVOUR_EXPIRY_MARGIN_MS))
                {
                    std::string gifted = GiftCreatures(SPELL_XALATATHS_GIFT_DEVOUR, nullptr, 0);
                    TC_LOG_INFO("server.mythicplus", "{}: failure: Devouring Rift on {} ran out (the aura expired, {} ms from its expiry) with heal absorb {} left: "
                        "Xal'atath's Gift {} on {}", Prefix(), player->GetName(), leftMs, removed.AbsorbLeft, SPELL_XALATATHS_GIFT_DEVOUR, gifted);
                    continue;
                }

                std::string buffed = BuffPlayers(SPELL_RIFT_ESSENCE);
                TC_LOG_INFO("server.mythicplus", "{}: success: Devouring Rift on {} removed {} ms before it ran out (heal absorb {} at the last read, {}): Rift Essence {} on {}",
                    Prefix(), player->GetName(), leftMs, removed.AbsorbLeft, removed.AbsorbLeft <= 0 ? "healed through" : "dispelled or healed through",
                    SPELL_RIFT_ESSENCE, buffed);
                continue;
            }

            rift.AbsorbLeft = GetAuraAmount(player, SPELL_DEVOURING_RIFT, EFFECT_0);
            ++i;
        }
    }

    std::string DespawnActive() override
    {
        uint32 count = 0;
        for (Rift const& rift : _rifts)
            if (Player* player = ObjectAccessor::GetPlayer(_map, rift.Player))
                if (player->HasAura(SPELL_DEVOURING_RIFT))
                {
                    player->RemoveAurasDueToSpell(SPELL_DEVOURING_RIFT);
                    ++count;
                }
        _rifts.clear();
        return Trinity::StringFormat("{} Devouring Rift(s)", count);
    }

    std::string DescribeActive() const override { return Trinity::StringFormat("{} Devouring Rift(s)", _rifts.size()); }

private:
    struct Rift
    {
        ObjectGuid Player;
        uint32 ExpireMs;
        int64 AbsorbLeft;
    };
    std::vector<Rift> _rifts;
};
}

// ----- XalatathBargain -----------------------------------------------------------------------------------------------------

std::unique_ptr<XalatathBargain> XalatathBargain::Create(ChallengeModeRun const* run, InstanceMap* map)
{
    if (run->HasAffix(KEYSTONE_AFFIX_XALATATHS_BARGAIN_ASCENDANT))
        return std::make_unique<XalatathBargainAscendant>(run, map);
    if (run->HasAffix(KEYSTONE_AFFIX_XALATATHS_BARGAIN_VOIDBOUND))
        return std::make_unique<XalatathBargainVoidbound>(run, map);
    if (run->HasAffix(KEYSTONE_AFFIX_XALATATHS_BARGAIN_DEVOUR))
        return std::make_unique<XalatathBargainDevour>(run, map);
    return nullptr;
}

XalatathBargain::XalatathBargain(ChallengeModeRun const* run, InstanceMap* map, int32 affixId, char const* name, uint32 castSpellId)
    : _run(run), _map(map), _affixId(affixId), _name(name), _castSpellId(castSpellId), _combatMs(0), _castLeftMs(0), _casting(false), _castCount(0)
{
}

XalatathBargain::~XalatathBargain() = default;

std::string XalatathBargain::Prefix() const
{
    return Trinity::StringFormat("Mythic+: Xal'atath's Bargain: {} ({}) in keystone {} +{} (instance {})", _name, _affixId, _run->GetChallengeMode()->ID,
        _run->GetLevel(), _map->GetInstanceId());
}

std::vector<Player*> XalatathBargain::GetPlayers() const
{
    std::vector<Player*> players;
    _map->DoOnPlayers([&players](Player* player)
    {
        if (player->IsAlive() && !player->IsGameMaster())
            players.push_back(player);
    });
    return players;
}

Player* XalatathBargain::FindTank(Player* fallback) const
{
    for (Player* player : GetPlayers())
        if (ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry())
            if (spec->Role == 0)
                return player;
    return fallback;
}

Player* XalatathBargain::FindFighter() const
{
    for (Player* player : GetPlayers())
        if (player->IsInCombat())
            return player;
    return nullptr;
}

void XalatathBargain::Update(uint32 diff)
{
    UpdateActive(diff);

    if (_casting)
    {
        if (_castLeftMs > diff)
        {
            _castLeftMs -= diff;
            return;
        }

        _casting = false;
        _castLeftMs = 0;
        Creature* xalatath = GetXalatath();
        Player* near = ObjectAccessor::GetPlayer(_map, _castNear);
        if (!near || !near->IsAlive())
            near = FindFighter();
        if (!near)
        {
            std::vector<Player*> players = GetPlayers();
            near = players.empty() ? nullptr : players.front();
        }
        if (!xalatath || !near)
        {
            TC_LOG_INFO("server.mythicplus", "{}: cast {} ended without {}", Prefix(), _castSpellId, !xalatath ? "Xal'atath" : "a living player");
            return;
        }
        OnCastComplete(xalatath, near);
        return;
    }

    // the bargain runs while the party fights: only combat time counts towards the next cast
    Player* fighter = FindFighter();
    if (!fighter)
        return;

    _combatMs += diff;
    if (_combatMs < BARGAIN_INTERVAL_MS)
        return;

    Trigger(fighter, "after 60 s of combat");
}

bool XalatathBargain::Trigger(Player* near, char const* reason)
{
    if (!near)
        near = FindFighter();
    if (!near)
    {
        std::vector<Player*> players = GetPlayers();
        near = players.empty() ? nullptr : players.front();
    }
    if (!near)
        return false;

    _combatMs = 0;
    Creature* xalatath = SummonXalatath(near);
    SpellCastResult result = SPELL_FAILED_ERROR;
    if (xalatath)
        result = xalatath->CastSpell(xalatath, _castSpellId, CastSpellExtraArgs());

    _castNear = near->GetGUID();
    _castLeftMs = GetCastTimeMs(_castSpellId);
    _casting = true;
    ++_castCount;

    TC_LOG_INFO("server.mythicplus", "{}: Xal'atath casts {} near {} ({}), cast {} of the run: cast result {}, resolves in {} ms", Prefix(), _castSpellId,
        near->GetName(), reason, _castCount, uint32(result), _castLeftMs);
    return true;
}

Creature* XalatathBargain::SummonXalatath(Player* near)
{
    Position pos = near->GetPosition();
    near->MovePositionToFirstCollision(pos, 4.0f, float(M_PI));
    pos.SetOrientation(pos.GetAbsoluteAngle(near));

    if (Creature* xalatath = GetXalatath())
    {
        xalatath->NearTeleportTo(pos);
        return xalatath;
    }

    TempSummon* xalatath = near->SummonCreature(NPC_XALATATH, pos, TEMPSUMMON_MANUAL_DESPAWN);
    if (!xalatath)
    {
        TC_LOG_ERROR("server.mythicplus", "{}: Xal'atath ({}) could not be summoned", Prefix(), NPC_XALATATH);
        return nullptr;
    }

    xalatath->SetUninteractible(true);
    xalatath->SetImmuneToAll(true);
    _xalatath = xalatath->GetGUID();
    return xalatath;
}

Creature* XalatathBargain::GetXalatath() const
{
    Creature* xalatath = _map->GetCreature(_xalatath);
    return xalatath && xalatath->IsInWorld() ? xalatath : nullptr;
}

Creature* XalatathBargain::SummonBargainCreature(uint32 entry, Position const& pos, Player* levelSource) const
{
    TempSummon* creature = _map->SummonCreature(entry, pos);
    if (!creature)
    {
        TC_LOG_ERROR("server.mythicplus", "{}: creature {} could not be summoned", Prefix(), entry);
        return nullptr;
    }

    // the world DB template is a friendly faction without content tuning: the bargain makes it a hostile creature of the
    // party's level with the run's Challenger's Might
    creature->SetFaction(FACTION_MONSTER);
    creature->SetLevel(levelSource->GetLevel());
    creature->UpdateLevelDependantStats();
    creature->SetReactState(REACT_PASSIVE);
    _run->ApplyScaling(creature);
    creature->SetFullHealth();
    return creature;
}

std::string XalatathBargain::BuffPlayers(uint32 spellId) const
{
    std::vector<std::string> buffed;
    for (Player* player : GetPlayers())
        if (Aura const* aura = player->AddAura(spellId, player))
            buffed.push_back(Trinity::StringFormat("{} x{}", player->GetName(), uint32(aura->GetStackAmount())));
    return Trinity::StringFormat("{} players{}{}", buffed.size(), buffed.empty() ? "" : ": ", fmt::format("{}", fmt::join(buffed, ", ")));
}

std::string XalatathBargain::GiftCreatures(uint32 spellId, double const* amounts, uint32 effMask) const
{
    std::vector<Creature*> creatures;
    _map->DoOnPlayers([&creatures](Player* player)
    {
        for (auto const& [guid, ref] : player->GetCombatManager().GetPvECombatRefs())
        {
            Creature* creature = ref->GetOther(player)->ToCreature();
            if (creature && creature->IsAlive() && !IsBargainCreature(creature) && std::find(creatures.begin(), creatures.end(), creature) == creatures.end())
                creatures.push_back(creature);
        }
    });

    std::vector<std::string> gifted;
    for (Creature* creature : creatures)
    {
        Aura const* gift = amounts ? ApplyAuraWithAmounts(creature, creature, spellId, effMask, amounts) : creature->AddAura(spellId, creature);
        if (gift)
            gifted.push_back(Trinity::StringFormat("{} x{}", creature->GetName(), uint32(gift->GetStackAmount())));
    }
    return Trinity::StringFormat("{} creature(s) in combat{}{}", gifted.size(), gifted.empty() ? "" : ": ", fmt::format("{}", fmt::join(gifted, ", ")));
}

void XalatathBargain::Despawn(char const* reason)
{
    std::string despawned = DespawnActive();
    bool hadXalatath = GetXalatath() != nullptr;
    if (Creature* xalatath = GetXalatath())
        xalatath->DespawnOrUnsummon();
    _xalatath.Clear();
    _casting = false;
    _castLeftMs = 0;

    TC_LOG_INFO("server.mythicplus", "{}: despawned on {}: {}, Xal'atath {}", Prefix(), reason, despawned, hadXalatath ? "despawned" : "not summoned");
}

std::string XalatathBargain::GetDebugInfo() const
{
    return Trinity::StringFormat("Xal'atath's Bargain: {} ({}): {} cast(s), combat {} ms of {} ms, {}{}", _name, _affixId, _castCount, _combatMs, BARGAIN_INTERVAL_MS,
        _casting ? Trinity::StringFormat("casting {} ({} ms left), ", _castSpellId, _castLeftMs) : std::string(), DescribeActive());
}
