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

#include "BotAmbientHeal.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEncounterReport.h"
#include "BotPerf.h"
#include "BotPreyMgr.h"
#include "BotPullPlanOrders.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotTalentMgr.h"
#include "BotTankTools.h"
#include "BotThreatPictures.h"
#include "SpellAuraEffects.h"

namespace
{
float HealthPct(Unit const* unit)
{
    return unit && unit->GetMaxHealth() ? 100.0f * float(unit->GetHealth()) / float(unit->GetMaxHealth()) : 0.0f;
}
    /// The bot a heal or a hit is credited to - the unit itself, or the player owning the pet, guardian or
    /// totem that landed it - when that player is a bot; nullptr otherwise (a real player, a creature, no unit).
    Player* CreditedBot(Unit* unit)
    {
        if (!unit)
            return nullptr;
        Player* const player = unit->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
            return nullptr;
        return player;
    }

    struct AbsorbPart { ObjectGuid victim; uint32 spell; uint32 amount; uint32 ms; bool own; };
    /// The absorbing auras' parts of the hit being resolved on this thread; taken by the damage log that follows in the same call.
    thread_local std::vector<AbsorbPart> t_absorbParts;

    struct TakenRow
    {
        Unit* attacker = nullptr;
        Unit* victim = nullptr;
        uint32 spell = 0;
        uint32 school = 0;
        char const* kind = "other";
        char const* outcome = "normal";
        uint32 original = 0;       // the packet's original damage: the hit before the absorb, resist and block of this row
        uint32 damage = 0;         // the packet's damage: what DealDamage was given
        uint32 absorbed = 0;
        uint32 blocked = 0;
        uint32 resisted = 0;
        bool avoided = false;
        bool killed = false;
        bool healthKnown = true;   // false: only `damage` is known (a melee kill's overkill)
        uint32 preHitHealth = 0;   // 0 = not carried by the packet
        bool beforeHit = false;    // the packet is sent before the damage is dealt (a melee swing): the victim's health is the pre-hit one
        bool melee = false;        // a melee swing row: carries the victim's mitigation fields below
        uint32 clean = 0;          // the swing's CleanDamage: the armor reduction plus the blocked or avoided part
        uint32 armor = 0;          // the victim's armor at the swing
        float versDr = 0.0f;       // the victim's versatility damage reduction, percent
        std::string takenAuras;    // the victim's damage-taken percent auras on the swing's school: `spell:amount`
        float blockPct = 0.0f, critBlockPct = 0.0f, parryPct = 0.0f, dodgePct = 0.0f;   // the victim's chances at the swing
        bool front = true;         // the attacker stands in the victim's front half (it can dodge, parry and block it)
        bool castNoDefense = false; // the victim's cast or channel takes its dodge, parry and block away
    };

    void EmitTaken(TakenRow const& r)
    {
        Unit* const victim = r.victim;
        std::vector<std::pair<uint32, uint32>> merged;
        uint32 staggered = 0, ownAbsorbed = 0, partsSum = 0;
        uint32 const now = getMSTime();
        t_absorbParts.erase(std::remove_if(t_absorbParts.begin(), t_absorbParts.end(), [&](AbsorbPart const& a)
        {
            bool const mine = a.victim == victim->GetGUID();
            if (mine && now - a.ms <= 1000)
            {
                if (a.spell == BotTankTools::DEFER_AURA)
                    staggered += a.amount;
                else if (a.own)
                    ownAbsorbed += a.amount;
                partsSum += a.amount;
                auto it = std::find_if(merged.begin(), merged.end(), [&](auto const& m) { return m.first == a.spell; });
                if (it != merged.end())
                    it->second += a.amount;
                else
                    merged.emplace_back(a.spell, a.amount);
            }
            return mine || now - a.ms > 1000;
        }), t_absorbParts.end());
        // An absorb with no SpellAbsorbLog (split damage): the remainder is listed as aura 0.
        if (!r.avoided && partsSum < r.absorbed)
            merged.emplace_back(0, r.absorbed - partsSum);
        std::string text;
        for (auto const& [spell, amount] : merged)
        {
            if (!text.empty())
                text += ',';
            text += std::to_string(spell) + ':' + std::to_string(amount);
        }
        // DealDamage removes damage / the victim's health multiplier for this attacker (the packet carries the damage before it).
        double const healthMult = r.attacker ? victim->GetHealthMultiplierForTarget(r.attacker) : 1.0;
        double const damageMult = r.attacker ? r.attacker->GetDamageMultiplierForTarget(victim) : 1.0;
        uint32 removed = healthMult > 0.0 ? uint32(r.damage / healthMult) : r.damage;
        uint32 overkill = 0;
        bool killed = r.killed;
        if (r.preHitHealth)
        {
            if (removed >= r.preHitHealth)
            {
                killed = true;
                overkill = removed - r.preHitHealth;
                removed = r.preHitHealth;
            }
        }
        BotPerf::Scope const perfScope(BotPerf::Id::EventLogRow);
        BotRow row(BotRowTable::DamageTaken);
        row.Bot(victim->ToPlayer()).Who(r.attacker).Int(r.spell).Int(r.school).Text(r.kind).Text(r.outcome)
            .Int(r.original).Int(r.damage).Scaled(damageMult, 1000000.0).Scaled(healthMult, 1000000.0)
            .Int(r.avoided ? 0 : removed).Int(overkill).Int(r.absorbed).Text(std::move(text))
            .Int(r.blocked).Int(r.resisted).Int(staggered).Int(ownAbsorbed)
            .Int(r.beforeHit ? (killed ? 0 : int64(victim->GetHealth() - removed)) : int64(victim->GetHealth())).Int(int64(victim->GetMaxHealth()))
            .Int(killed ? 1 : 0);
        if (r.melee)
            row.Int(r.clean).Int(r.armor).Milli(r.versDr).Text(r.takenAuras).Milli(r.blockPct).Milli(r.critBlockPct).Milli(r.parryPct)
                .Milli(r.dodgePct).Int(r.front ? 1 : 0).Int(r.castNoDefense ? 1 : 0);
        else
            for (uint8 i = 0; i < 10; ++i)
                row.Null();
        row.Emit();
    }

    /// The `damage_done` row of a hit of \a bot, landed by \a attacker (the bot, its pet or its guardian).
    void WriteDamageDone(Player* bot, Unit* attacker, Unit* victim, uint32 amount, uint32 absorbed, uint32 damageType, SpellInfo const* spellInfo,
        bool killed, bool crit, bool reflected)
    {
        if (!sBotEventLog->HealAmountsEnabled())
            return;
        BotPerf::Scope const perfScope(BotPerf::Id::EventLogRow);
        // The kinds of `damage_done`.
        enum : uint8 { KIND_MELEE = 0, KIND_SPELL = 1, KIND_PERIODIC = 2, KIND_OTHER = 3 };
        uint8 kind = KIND_OTHER;
        switch (DamageEffectType(damageType))
        {
            case SPELL_DIRECT_DAMAGE: kind = KIND_SPELL; break;
            case DOT: kind = KIND_PERIODIC; break;
            case DIRECT_DAMAGE: kind = spellInfo ? KIND_SPELL : KIND_MELEE; break;
            default: break;
        }
        BotRow row(BotRowTable::DamageDone);
        row.Bot(bot).Int(spellInfo ? spellInfo->Id : 0).Who(victim).Int(amount).Int(absorbed).Int(kind)
            .Int((killed ? 1 : 0) | (crit ? 2 : 0) | (reflected ? 4 : 0));
        if (ObjectGuid const& summon = BotEncounterReport::DepartedSummon(); attacker == bot && !summon.IsEmpty())
            row.Departed(summon);
        else
            row.Who(attacker != bot ? attacker : nullptr);
        row.Emit();
    }

    char const* DamageKind(bool periodic) { return periodic ? "periodic" : "spell"; }
}


void BotAI::NoteKill(Player* bot, Unit* attacker)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai)
        return;
    ai->FillKill(ai->_evKill, bot, attacker);
    sBotQuestMgr->NoteBotKilled(bot, attacker);
    sBotPreyMgr->NoteBotKilled(bot, attacker);
}

/// Spirit of Redemption absorbs a lethal hit and the death comes 15 s later from the aura ending, with no
/// `Unit::Kill`; the hit's attacker is stashed here and the death edge reads it when `_evKill` stayed empty.
void BotAI::NoteSpiritOfRedemption(Player* bot, Unit* attacker)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai)
        return;
    ai->_evSpiritHp = HealthPct(bot);
    ai->_evSpiritMs = getMSTime();
    ai->FillKill(ai->_evSpiritKill, bot, attacker);
}

void BotAI::FillKill(EvKill& k, Player* bot, Unit* attacker)
{
    BotAI* const ai = this;
    k = EvKill();
    k.Valid = true;
    if (sBotEventLog->Enabled())
        k.Ready = sBotRotationMgr->DefensivesReadyJson(bot);
    bool const killer = attacker && attacker != bot;
    if (killer)
    {
        k.Cause = attacker->GetTypeId() == TYPEID_PLAYER ? "player" : "creature";
        k.KillerEntry = attacker->GetEntry();
        k.KillerGuid = attacker->GetGUID().ToString();
        k.KillerName = attacker->GetName();
        k.KillerLevel = attacker->GetLevelForTarget(bot);
        k.KillerRawLevel = attacker->GetLevel();
        k.KillerMaxHp = attacker->GetMaxHealth();
        // The fight that opened and killed the bot between two updates: its opener is the killer.
        ai->_evLethalGuid = attacker->GetGUID();
        uint32 attackers = 0;
        bool counted = false;
        for (Unit* const a : bot->getAttackers())
            if (a && a->IsAlive())
            {
                ++attackers;
                counted = counted || a == attacker;
            }
        ai->_evAttackersLast = std::max(ai->_evAttackersLast, attackers + (counted ? 0u : 1u));
    }
    else if (ai->_evEnvMs && getMSTimeDiff(ai->_evEnvMs, getMSTime()) <= 2000)
    {
        k.Cause = "environmental";
        k.EnvType = ai->_evEnvType;
    }
    else
        k.Cause = "self";
    k.BotMaxHp = bot->GetMaxHealth();
    k.Map = bot->GetMapId();
    k.X = bot->GetPositionX();
    k.Y = bot->GetPositionY();
    k.Z = bot->GetPositionZ();
    k.Instance = bot->GetMap() && bot->GetMap()->IsDungeon();
}

void BotAI::NoteHealDone(HealInfo const& healInfo, bool crit, bool periodic)
{
    if (!periodic)
        BotAmbientHeal::Note(healInfo);
    // A direct heal the bot's own spell landed on any unit verifies an area heal (always, events or not).
    if (!periodic && healInfo.GetSpellInfo() && healInfo.GetHealer() && healInfo.GetHealer()->GetTypeId() == TYPEID_PLAYER)
    {
        Player* const healerPlayer = healInfo.GetHealer()->ToPlayer();
        if (healerPlayer->GetSession() && healerPlayer->GetSession()->IsBotSession())
        {
            sBotRotationMgr->NoteHealLanded(healerPlayer, healInfo.GetSpellInfo()->Id, healInfo.GetTarget());
            NoteGroupCooldownHit(healerPlayer, ObjectGuid::Empty, ObjectGuid::Empty, healInfo.GetSpellInfo()->Id, healInfo.GetTarget());
            // An external that is a heal alone leaves no aura: Lay on Hands.
            NoteExternalHit(healerPlayer, healInfo.GetSpellInfo()->Id, healInfo.GetTarget());
        }
    }
    // The fight's effective healing: the target planner's strategy reads the healers' rate.
    if (Player* const credited = CreditedBot(healInfo.GetHealer()); credited && healInfo.GetEffectiveHeal())
        if (BotAI* const ai = dynamic_cast<BotAI*>(credited->GetAI()))
        {
            if (!ai->_fightHealingSinceMs)
                ai->_fightHealingSinceMs = getMSTime() ? getMSTime() : 1;
            ai->_fightHealing += healInfo.GetEffectiveHeal();
        }
    if (!sBotEventLog->HealAmountsEnabled())
        return;
    Unit* const healer = healInfo.GetHealer();
    Unit* const target = healInfo.GetTarget();
    Player* const bot = CreditedBot(healer);
    if (!bot || !target)
        return;
    // `amount` is the heal as rolled (crit and modifiers in, before the heal absorb); the absorb takes its part first,
    // `effective` is the health the target gained and the rest is overheal.
    uint32 const amount = healInfo.GetOriginalHeal();
    uint32 const absorbed = healInfo.GetAbsorb();
    // A heal of 0 with nothing absorbed (a Health Leech that heals nothing) is no event.
    if (amount == 0 && absorbed == 0)
        return;
    BotPerf::Scope const perfScope(BotPerf::Id::EventLogRow);
    BotRow(BotRowTable::HealDone).Bot(bot).Int(healInfo.GetSpellInfo() ? healInfo.GetSpellInfo()->Id : 0).Who(target)
        .Int(amount).Int(healInfo.GetEffectiveHeal()).Int(absorbed).Int((crit ? 1 : 0) | (periodic ? 2 : 0))
        .Int(int64(target->GetHealth())).Int(int64(target->GetMaxHealth())).Who(healer != bot ? healer : nullptr).Emit();
}

void BotAI::NoteDamageDone(Unit* attacker, Unit* victim, uint32 amount, uint32 absorbed, uint32 damageType, SpellInfo const* spellInfo, bool killed, bool crit)
{
    if (victim && victim->IsPlayer() && victim->GetMap() && (killed || victim->HealthBelowPct(50)))
        WakeBots(victim->GetMap());
    sBotRotationMgr->NoteDamageDealt(attacker, victim, amount);
    if (!victim)
        return;
    // A reflected spell's damage is its reflector's in the event; it is no part of the member's own damage rate.
    Unit* const reflector = BotEncounterReport::ReflectorOf(attacker, victim);
    if (reflector)
        attacker = reflector;
    Player* const bot = CreditedBot(attacker);
    if (!bot)
        return;
    // The fight's damage and the damage per unit: a target order's outcome and the dealer's rate the target planner reads.
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()); ai && victim != bot && !reflector)
    {
        // The corpse of a creature that despawns as it dies is gone before the next update could read it.
        if (killed)
            for (EvVictim& v : ai->_evVictims)
                if (v.Guid == victim->GetGUID())
                    v.Dead = true;
        if (!ai->_fightDamageSinceMs)
            ai->_fightDamageSinceMs = getMSTime() ? getMSTime() : 1;
        ai->_fightDamage += amount;
        ai->_damageByUnit[victim->GetGUID()] += amount;
    }
    if (attacker == bot && damageType != DOT && !reflector)
        BotThreatPictures::NoteHit(bot, victim, float(amount) + float(absorbed), !spellInfo);
    WriteDamageDone(bot, attacker, victim, amount, absorbed, damageType, spellInfo, killed, crit, reflector != nullptr);
}

void BotAI::NoteDamageAbsorbed(Unit* attacker, Unit* victim, uint32 absorbed, uint32 damageType, SpellInfo const* spellInfo, bool crit)
{
    Unit* const reflector = BotEncounterReport::ReflectorOf(attacker, victim);
    if (reflector)
        attacker = reflector;
    if (Player* const bot = CreditedBot(attacker))
        WriteDamageDone(bot, attacker, victim, 0, absorbed, damageType, spellInfo, false, crit, reflector != nullptr);
}

void BotAI::NoteTrackedAura(Player* player, Aura const* aura, bool applied, uint8 removeMode)
{
    if (!player || !aura || !sBotEventLog->Enabled())
        return;
    std::vector<uint32> const& tracked = sBotConfig->EventLog.TrackedAuras;
    if (tracked.empty() || std::find(tracked.begin(), tracked.end(), aura->GetId()) == tracked.end())
        return;
    if (!player->GetSession() || !player->GetSession()->IsBotSession())
        return;
    Unit const* const caster = aura->GetCaster();
    BotEvent ev("Combat", "metrics", "aura");
    ev.Bot(player).Str("what", applied ? "apply" : "remove").UInt("spell", aura->GetId()).Bool("tracked", true)
        .Str("caster", caster ? caster->GetName() : std::string()).Bool("self", caster == player)
        .UInt("stacks", aura->GetStackAmount()).Int("max_duration_ms", aura->GetMaxDuration()).Int("remaining_ms", aura->GetDuration());
    if (!applied)
        ev.UInt("remove_mode", removeMode);
    ev.Emit();
}

bool BotAI::IsBotVictim(Unit const* victim)
{
    if (!sBotEventLog->HealAmountsEnabled())
        return false;
    if (!victim || !victim->IsPlayer())
        return false;
    Player const* const player = victim->ToPlayer();
    return player->GetSession() && player->GetSession()->IsBotSession();
}

void BotAI::NoteAbsorbPart(Unit const* victim, uint32 spellId, uint32 amount)
{
    if (!amount || !IsBotVictim(victim))
        return;
    // The victim's own absorb: an aura it cast on itself (a tank's mitigation), not one another member gave it.
    t_absorbParts.push_back({ victim->GetGUID(), spellId, amount, getMSTime(), victim->HasAura(spellId, victim->GetGUID()) });
}

void BotAI::NoteWhiteHitDone(Unit* attacker, Unit* victim, WeaponAttackType attType, uint32 spell, char const* outcome, uint32 original, uint32 absorbed)
{
    if (!sBotEventLog->HealAmountsEnabled() || !attacker || !victim)
        return;
    Player* const bot = attacker->ToPlayer();
    if (!bot)
    {
        // A bot's pet or guardian swing: the owner's row, so a window over the bot sums its pets' melee too.
        Player* const owner = attacker->GetOwnerGUID().IsPlayer() ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (owner && owner->GetSession() && owner->GetSession()->IsBotSession())
            BotRow(BotRowTable::DamagePetWhite).Bot(owner).Who(attacker).Who(victim).Text(outcome).Int(original).Int(absorbed).Emit();
        return;
    }
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    UnitMods const unitMod = attType == OFF_ATTACK ? UNIT_MOD_DAMAGE_OFFHAND : attType == RANGED_ATTACK ? UNIT_MOD_DAMAGE_RANGED : UNIT_MOD_DAMAGE_MAINHAND;
    float autoPct = 1.0f;
    std::string auras;
    auto note = [&auras](AuraEffect const* eff)
    {
        if (!auras.empty())
            auras += ',';
        auras += std::to_string(eff->GetId()) + ':' + std::to_string(eff->GetAmount());
    };
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOD_AUTOATTACK_DAMAGE))
    {
        AddPct(autoPct, eff->GetAmount());
        note(eff);
    }
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
        if (eff->GetMiscValue() & SPELL_SCHOOL_MASK_NORMAL)
            note(eff);
    // The critical strike rating auras (an item's stacking proc carries its stacks in the amount).
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOD_RATING))
        if (eff->GetMiscValue() & (1 << CR_CRIT_MELEE))
            note(eff);
    char const* hand = attType == OFF_ATTACK ? "off" : attType == RANGED_ATTACK ? "ranged" : "main";
    BotRow(BotRowTable::DamageWhite).Bot(bot).Int(spell).Text(hand).Text(outcome).Int(original).Int(absorbed).Who(victim)
        .Milli(bot->GetTotalAttackPowerValue(attType)).Scaled(bot->m_activePlayerData->ModDamageDonePercent[SPELL_SCHOOL_NORMAL], 1000000.0)
        .Scaled(autoPct, 1000000.0).Scaled(bot->GetPctModifierValue(unitMod, TOTAL_PCT), 1000000.0)
        .Milli(bot->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + bot->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY))
        .Milli(bot->m_activePlayerData->CritPercentage).Int(uint32(bot->m_activePlayerData->CombatRatings[CR_CRIT_MELEE]))
        .Milli(bot->GetStat(bot->GetPrimaryStat())).Text(std::move(auras)).Emit();
}

void BotAI::NoteMeleeTaken(CalcDamageInfo const* info)
{
    if (info->TargetState != VICTIMSTATE_IS_IMMUNE && info->TargetState != VICTIMSTATE_EVADES && info->TargetState != VICTIMSTATE_DODGE
        && info->TargetState != VICTIMSTATE_PARRY && !(info->HitInfo & HITINFO_MISS))
        NoteWhiteHitDone(info->Attacker, info->Target, info->AttackType, 0,
            (info->HitInfo & HITINFO_CRITICALHIT) ? "crit" : (info->HitInfo & HITINFO_GLANCING) ? "glancing" : (info->HitInfo & HITINFO_BLOCK) ? "block" : "normal",
            info->OriginalDamage, info->Absorb);
    Unit* const victim = info->Target;
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = info->Attacker;
    r.victim = victim;
    r.kind = "melee";
    r.school = info->DamageSchoolMask;
    r.melee = true;
    r.clean = info->CleanDamage;
    r.armor = victim->GetArmor();
    if (Player const* const victimPlayer = victim->ToPlayer())
    {
        r.versDr = victimPlayer->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_TAKEN) + victimPlayer->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY) / 2.0f;
        r.blockPct = victimPlayer->m_activePlayerData->BlockPercentage;
        r.parryPct = victimPlayer->m_activePlayerData->ParryPercentage;
        r.dodgePct = victimPlayer->m_activePlayerData->DodgePercentage;
        r.front = !info->Attacker || victim->HasInArc(float(M_PI), info->Attacker);
        r.castNoDefense = victim->IsCastingWithoutDefense();
        r.critBlockPct = victimPlayer->GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE);
    }
    for (AuraType type : { SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT })
        for (AuraEffect const* eff : victim->GetAuraEffectsByType(type))
        {
            if (type == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN && !(eff->GetMiscValue() & info->DamageSchoolMask))
                continue;
            if (!r.takenAuras.empty())
                r.takenAuras += ',';
            r.takenAuras += std::to_string(eff->GetId()) + ':' + std::to_string(int32(eff->GetAmount()));
        }
    // The outcome is read from the packet's hit flags and victim state (the second `SendAttackStateUpdate` overload
    // leaves the core's own HitOutCome unset).
    if (info->TargetState == VICTIMSTATE_IS_IMMUNE) { r.outcome = "immune"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_EVADES) { r.outcome = "evade"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_DODGE) { r.outcome = "dodge"; r.avoided = true; }
    else if (info->TargetState == VICTIMSTATE_PARRY) { r.outcome = "parry"; r.avoided = true; }
    else if (info->HitInfo & HITINFO_MISS) { r.outcome = "miss"; r.avoided = true; }
    else if (info->HitInfo & HITINFO_CRITICALHIT) r.outcome = "crit";
    else if (info->HitInfo & HITINFO_CRUSHING) r.outcome = "crushing";
    else if (info->HitInfo & HITINFO_GLANCING) r.outcome = "glancing";
    else if (info->HitInfo & HITINFO_BLOCK) r.outcome = "block";
    if (!r.avoided)
    {
        r.original = info->OriginalDamage;
        r.damage = info->Damage;
        r.absorbed = info->Absorb;
        r.blocked = info->Blocked;
        r.resisted = info->Resist;
        // `Unit::AttackerStateUpdate` sends this packet before `DealMeleeDamage`: the victim's health is the pre-hit one.
        r.preHitHealth = victim->GetHealth();
        r.beforeHit = true;
    }
    EmitTaken(r);
}

void BotAI::NoteSpellTaken(SpellNonMeleeDamage const* log)
{
    if (log->Spell && log->Spell->IsAutoRepeatRangedSpell() && !log->periodicLog)
        NoteWhiteHitDone(log->attacker, log->target, RANGED_ATTACK, log->Spell->Id,
            log->blocked ? "block" : (log->HitInfo & SPELL_HIT_TYPE_CRIT) ? "crit" : "normal", log->originalDamage, log->absorb);
    Unit* const victim = log->target;
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = log->attacker;
    r.victim = victim;
    r.spell = log->Spell ? log->Spell->Id : 0;
    r.school = log->schoolMask;
    r.kind = DamageKind(log->periodicLog);
    r.outcome = log->blocked ? "block" : (log->HitInfo & SPELL_HIT_TYPE_CRIT) ? "crit" : "normal";
    r.original = log->originalDamage;
    r.damage = log->damage;
    r.absorbed = log->absorb;
    r.blocked = log->blocked;
    r.resisted = log->resist;
    r.preHitHealth = log->preHitHealth;
    EmitTaken(r);
}

void BotAI::NotePeriodicTaken(Unit* victim, SpellPeriodicAuraLogInfo const* info)
{
    if (!IsBotVictim(victim))
        return;
    AuraType const type = info->auraEff->GetAuraType();
    if (type != SPELL_AURA_PERIODIC_DAMAGE && type != SPELL_AURA_PERIODIC_DAMAGE_PERCENT && type != SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE)
        return;
    TakenRow r;
    r.attacker = ObjectAccessor::GetUnit(*victim, info->auraEff->GetCasterGUID());
    r.victim = victim;
    r.spell = info->auraEff->GetId();
    r.school = info->auraEff->GetSpellInfo()->GetSchoolMask();
    r.kind = "periodic";
    r.outcome = info->critical ? "crit" : "normal";
    r.original = info->originalDamage;
    r.damage = info->damage;
    r.absorbed = info->absorb;
    r.resisted = info->resist;
    // `overDamage` is the tick's damage above the health it was dealt to (the log is built before the hit)
    if (info->overDamage)
        r.preHitHealth = info->damage > info->overDamage ? info->damage - info->overDamage : 1;
    EmitTaken(r);
}

void BotAI::NoteDamageShieldTaken(Unit* attacker, Unit* victim, SpellInfo const* spell, uint32 damage, uint32 original, uint32 absorbed, uint32 resisted)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = attacker;
    r.victim = victim;
    r.spell = spell ? spell->Id : 0;
    r.school = spell ? uint32(spell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL);
    r.kind = "spell";
    r.outcome = "damage_shield";
    r.original = original;
    r.damage = damage;
    r.absorbed = absorbed;
    r.resisted = resisted;
    r.preHitHealth = victim->GetHealth();
    r.beforeHit = true;
    EmitTaken(r);
}

void BotAI::NoteEnvironmentalTaken(Player* victim, uint32 damage, uint32 absorbed, uint32 resisted, uint32 healthRemoved)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = nullptr;
    r.victim = victim;
    r.kind = "other";
    r.original = damage + absorbed + resisted;
    r.damage = healthRemoved;
    r.absorbed = absorbed;
    r.resisted = resisted;
    EmitTaken(r);
}

void BotAI::NoteDamageAvoided(Unit* attacker, Unit* victim, SpellInfo const* spell, char const* kind, char const* outcome)
{
    if (!IsBotVictim(victim))
        return;
    TakenRow r;
    r.attacker = attacker;
    r.victim = victim;
    r.spell = spell ? spell->Id : 0;
    r.school = spell ? uint32(spell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL);
    r.kind = kind;
    r.outcome = outcome;
    r.avoided = true;
    EmitTaken(r);
}

void BotAI::NoteStaggerCleared(Unit* unit, uint32 spellId, double amount, double poolBefore, double poolAfter)
{
    if (!IsBotVictim(unit))
        return;
    BotEvent ev("Combat", "damage", "stagger_cleared");
    ev.Bot(unit->ToPlayer()).UInt("spell", spellId).UInt("amount", uint64(std::max(amount, 0.0)))
        .UInt("pool_before", uint64(std::max(poolBefore, 0.0))).UInt("pool_after", uint64(std::max(poolAfter, 0.0)));
    ev.Emit();
}

void BotAI::NoteEnvironmental(Player* bot, uint32 type, uint32 damage)
{
    if (!bot)
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
    {
        ai->_evEnvType = type;
        ai->_evEnvMs = getMSTime();
    }
    if (!sBotEventLog->Enabled())
        return;
    // One row per tick (drowning, fatigue, lava, fire, slime, fall); the store has one on-level (Bot.EventLog.Level >= 1).
    BotEvent ev("Combat", "death", "environmental");
    ev.Bot(bot).UInt("env_type", type).UInt("damage", damage).Real("hp", bot->GetHealthPct())
        .Bool("in_water", bot->IsInWater()).Bool("under_water", bot->IsUnderWater())
        .UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .UInt("motion", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType()));
    if (type == DAMAGE_LAVA)
    {
        // Where the lava is, for the pathing diagnosis.
        LiquidData liquid;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ(), {}, &liquid, bot->GetCollisionHeight());
        ev.UInt("liquid_status", uint32(status)).Real("liquid_level", liquid.level).UInt("liquid_type", liquid.entry)
            .UInt("liquid_flags", uint32(liquid.type_flags.AsUnderlyingType()));
    }
    ev.Emit();
}

/// The corpse-recovery revives write `Combat.death.revived` themselves, after `OnBotResurrected`
/// has counted this death, so the row exists before a step failure on the third death logs the bot out.
void BotAI::WriteRevived(char const* how, float offsetYd, uint32 now, WorldLocation const* at)
{
    auto const ctx = sBotQuestMgr->GetCombatContext(me);
    BotEvent row("Combat", "death", "revived");
    row.Bot(me).Span(ctx.Attempt, ctx.Trip)
        .Str("how", how).UInt("dead_ms", _evDeadSinceMs ? now - _evDeadSinceMs : 0)
        .Real("offset_yd", offsetYd).Int("step", ctx.Step).UInt("deaths_at_step", ctx.DeathsAtStep)
        .UInt("offset_tried", _evOffsetTried).UInt("offset_not_clear", _evOffsetNotClear)
        .UInt("offset_no_floor", _evOffsetNoFloor).UInt("offset_no_walk", _evOffsetNoWalk);
    if (at)
        row.UInt("at_map", at->GetMapId()).Real("at_x", at->GetPositionX()).Real("at_y", at->GetPositionY()).Real("at_z", at->GetPositionZ());
    row.Emit();
    _evOffsetTried = _evOffsetNotClear = _evOffsetNoFloor = _evOffsetNoWalk = 0;
    _evWasDead = false;
    _evKill = EvKill();
    _evSpiritKill = EvKill();
    _evLethalGuid.Clear();
}

void BotAI::TrackCombat(uint32 now)
{
    // A death ends the bot's flight leg (the core stopped its spline, StopOnDeath): after the revive the next
    // move is planned fresh, never the old leg's target. Before the event-log gate - the leg state is not an event; once
    // per death (the leg is Done after it).
    if (!me->IsAlive())
        sBotTravelMgr->CancelFlightLeg(me, "death");
    if (!sBotEventLog->Enabled())
        return;

    auto const ctx = sBotQuestMgr->GetCombatContext(me);
    auto const flushEngage = [&]()
    {
        Unit* const first = !_evFirst.IsEmpty() ? ObjectAccessor::GetUnit(*me, _evFirst) : nullptr;
        _evEngageOpen = false;
        BotEvent("Combat", "rotation", "engage").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("entry", first ? first->GetEntry() : 0).Str("guid", first ? first->GetGUID().ToString() : std::string())
            .Str("name", first ? first->GetName() : std::string()).Str("started_by", _evEngageBy)
            .Bool("talent_pending", _evTalentPending)
            .Real("distance", first ? me->GetDistance(first) : 0.0f).Real("bot_hp", _evHpFrom)
            .Real("target_hp", HealthPct(first)).Emit();
    };
    auto const endFight = [&](char const* result)
    {
        if (_evEngageOpen)
            flushEngage();
        uint32 kills = 0;
        for (EvVictim const& v : _evVictims)
            if (v.Dead)
                ++kills;
        BotEvent("Combat", "rotation", "fight_end").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("ms", now - _evFightStartMs).UInt("kills", kills).Str("result", result)
            .Real("hp_from", _evHpFrom).Real("hp_to", me->IsAlive() ? HealthPct(me) : 0.0f)
            .UInt("entry", _evLastEntry).Emit();
        _evInCombat = false;
        _evVictims.clear();
        _evRetreatSeen = false;
    };

    auto const died = [&](bool viaSpirit)
    {
        // The killer is what Unit::Kill saw (NoteKill), never a per-update sample.
        // Spirit of Redemption absorbs the lethal hit with no Unit::Kill; that hit's stash is its killer.
        EvKill const& k = viaSpirit ? _evSpiritKill : _evKill;
        BotEvent("Combat", "death", "died").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .Str("cause", k.Cause).UInt("env_type", k.EnvType)
            .UInt("killer_entry", k.KillerEntry).Str("killer_guid", k.KillerGuid).Str("killer_name", k.KillerName)
            .UInt("killer_level", k.KillerLevel).UInt("killer_raw_level", k.KillerRawLevel).UInt("killer_max_hp", k.KillerMaxHp)
            .UInt("bot_max_hp", k.Valid ? k.BotMaxHp : me->GetMaxHealth())
            .UInt("map", k.Valid ? k.Map : me->GetMapId()).Real("x", k.Valid ? k.X : me->GetPositionX())
            .Real("y", k.Valid ? k.Y : me->GetPositionY()).Real("z", k.Valid ? k.Z : me->GetPositionZ())
            .Bool("instance", k.Valid ? k.Instance : (me->GetMap() && me->GetMap()->IsDungeon()))
            .UInt("attackers", _evAttackersLast).Real("hp_before", viaSpirit ? _evSpiritHp : _evHpLast).Real("mana_before", _evManaLast)
            .Str("via", viaSpirit ? "spirit_of_redemption" : "kill").UInt("spirit_ms", viaSpirit ? getMSTimeDiff(_evSpiritMs, now) : 0)
            .Str("guide", ctx.Guide).Int("step", ctx.Step).UInt("quest_id", ctx.QuestId)
            .UInt("dungeon_map", me->GetMap() && me->GetMap()->IsDungeon() ? me->GetMapId() : 0)
            .Json("ready", sBotEventLog->Enabled() ? k.Ready.empty() ? sBotRotationMgr->DefensivesReadyJson(me) : k.Ready : "null").Emit();
    };

    // The death edge.
    if (!me->IsAlive())
    {
        if (!_evStarted)
        {
            // A session that starts on a dead bot: the previous session wrote `died`.
            _evStarted = true;
            _evWasDead = true;
            _evDeadSinceMs = now;
            return;
        }
        if (!_evWasDead)
        {
            _evWasDead = true;
            _evDeadSinceMs = now;
            // A fight that opened and killed the bot between two updates is still a fight.
            if (!_evInCombat && !_evLethalGuid.IsEmpty())
            {
                _evInCombat = true;
                _evFightStartMs = now;
                _evHpFrom = _evHpLast;
                _evVictims.clear();
                _evRetreatSeen = false;
                _evFirst = _evLethalGuid;
                _evEngageOpen = true;
                _evTalentPending = sBotTalentMgr->HasPendingChange(me);
                _evEngageBy = (_evBotEngageMs && _evBotEngageGuid == _evLethalGuid && getMSTimeDiff(_evBotEngageMs, now) <= 10000)
                    ? "bot" : "attacked";
                _evLastEntry = _evKill.KillerEntry;
            }
            if (_evInCombat)
                endFight("died");
            // A retreat still open at death closes before the death row.
            sBotQuestMgr->CloseRetreat(me, "died");
            // The pull plan re-plans for the death, also when a battle resurrection comes before its next tick.
            BotPullPlanOrders::NoteDeath(me);
            // A priest's death was written when its spirit rose; the end of the spirit is the row's second half.
            if (_evSpiritWritten && !_evKill.Valid)
                BotEvent("Combat", "death", "spirit_ended").Bot(me).Span(ctx.Attempt, ctx.Trip).UInt("spirit_ms", getMSTimeDiff(_evSpiritMs, now)).Emit();
            else
                died(false);
            _evSpiritWritten = false;
        }
        return;
    }
    _evStarted = true;
    // A revive the bot did not do itself (the corpse-recovery revives write their own row).
    if (_evWasDead)
        WriteRevived("resurrected_by_player", 0.0f, now);

    // Last values sampled alive: the death row reads them.
    _evLethalGuid.Clear();     // seen alive: no death is pending
    if (_evKill.Valid)
        _evKill = EvKill();
    if (_evSpiritKill.Valid && me->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION) && !_evSpiritWritten)
    {
        _evSpiritWritten = true;
        died(true);
    }
    if (_evSpiritKill.Valid && !me->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
    {
        _evSpiritKill = EvKill();
        _evSpiritWritten = false;
    }
    _evHpLast = HealthPct(me);
    _evManaLast = me->GetMaxPower(POWER_MANA) ? 100.0f * float(me->GetPower(POWER_MANA)) / float(me->GetMaxPower(POWER_MANA)) : 0.0f;
    uint32 attackers = 0;
    Unit* firstAttacker = nullptr;
    for (Unit* const a : me->getAttackers())
        if (a && a->IsAlive())
        {
            ++attackers;
            if (!firstAttacker || a->GetVictim() == me)
                if (!firstAttacker || firstAttacker->GetVictim() != me)
                    firstAttacker = a;
        }
    _evAttackersLast = attackers;

    bool const inCombat = me->IsInCombat();
    if (inCombat)
    {
        Unit* const victim = me->GetVictim();
        if (!_evInCombat)
        {
            _evFirst.Clear();
            _evInCombat = true;
            _evFightStartMs = now;
            _evHpFrom = HealthPct(me);
            _evKills = 0;
            _evVictims.clear();
            _evRetreatSeen = false;
            _evEngageOpen = true;
            _evTalentPending = sBotTalentMgr->HasPendingChange(me);
            _evEngageBy = "attacked";
        }
        auto const note = [&](Unit* u)
        {
            if (!u || u == me)
                return;
            for (EvVictim& v : _evVictims)
                if (v.Guid == u->GetGUID())
                {
                    v.LastMs = now;
                    return;
                }
            if (_evVictims.size() < 32)
                _evVictims.push_back({ u->GetGUID(), u->GetEntry(), false, now });
        };
        note(victim);
        for (Unit* const a : me->getAttackers())
            note(a);
        if (_evEngageOpen && _evFirst.IsEmpty())
        {
            if (victim)
                _evFirst = victim->GetGUID();
            else if (firstAttacker)
                _evFirst = firstAttacker->GetGUID();
            else if (!_evVictims.empty())
                _evFirst = _evVictims.front().Guid;
        }
        // The engage row names the first unit the combat shows; it waits (up to 1.5 s) for one.
        if (_evEngageOpen && (!_evFirst.IsEmpty() || now - _evFightStartMs > 1500))
        {
            // The bot's own pull: `EngageTarget` / `ChaseForEngage` stamped a unit of this fight
            // within the 10 s before the fight opened.
            if (_evBotEngageMs && !_evBotEngageGuid.IsEmpty() && getMSTimeDiff(_evBotEngageMs, _evFightStartMs) <= 10000)
            {
                bool own = _evBotEngageGuid == _evFirst;
                for (EvVictim const& v : _evVictims)
                    own = own || v.Guid == _evBotEngageGuid;
                if (own)
                    _evEngageBy = "bot";
            }
            flushEngage();
        }
        if (victim)
            _evLastEntry = victim->GetEntry();
        else if (firstAttacker)
            _evLastEntry = firstAttacker->GetEntry();
        if (ctx.Retreating)
            _evRetreatSeen = true;
    }

    if (_evInCombat)
    {
        bool anyAlive = false;
        for (EvVictim& v : _evVictims)
        {
            if (v.Dead)
                continue;
            Unit* const u = ObjectAccessor::GetUnit(*me, v.Guid);
            if (u && !u->IsAlive())
                v.Dead = true;
            else if (u)
                anyAlive = true;
        }
        if (!inCombat)
        {
            // An enemy still in the fight at its end that did not die got away: it evaded, or despawned.
            constexpr uint32 FIGHT_LAST_MS = 2000;
            uint32 kills = 0;
            bool gotAway = false;
            for (EvVictim const& v : _evVictims)
            {
                if (v.Dead)
                    ++kills;
                else if (getMSTimeDiff(v.LastMs, now) <= FIGHT_LAST_MS)
                    gotAway = true;
            }
            char const* result = "evade";
            if (_evRetreatSeen && (anyAlive || gotAway))
                result = "retreat";
            else if (kills > 0 && !gotAway)
                result = "won";
            endFight(result);
        }
    }
}
