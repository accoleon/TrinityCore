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

// BotRotationMgr: the spell helpers, Load, bot state, interrupt claims and ranks. The rotation DSL's parser is in BotRotationMgrDslParser.cpp, its gates in
// BotRotationMgrDslGates.cpp, the choice of strategy, rotation, specialization and role in BotRotationMgrStrategy.cpp, the combat tick in BotRotationMgrTick.cpp;
// the helpers they share are in BotRotationMgrInternal.h.

#include "BotRotationMgr.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotDb.h"
#include "BotDungeonMgr.h"
#include "BotInstanceController.h"
#include "BotKickBoard.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRotationMgrInternal.h"
#include "BotTurnMemo.h"
#include "CharacterDatabase.h"
#include "GameTime.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Pet.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <limits>
#include <mutex>
#include <set>

using namespace BotRotationDetail;

namespace
{
    // The interrupt **rank schedule**. The family's
    // `pve_order.interrupt_rank` picks the window a bot's kick may land in;
    // `RefreshInterruptRanks` assigns the rank (0..N-1 for the party's
    // interrupt-capable members, 0xFF for everyone else), and the window below
    // is read here. Rank 0 kicks at once - it is the plan-less
    // default, exactly like every bot outside a driven run.
    constexpr int64 BOT_INTERRUPT_RANK1_WINDOW_MS = 800;
    constexpr int64 BOT_INTERRUPT_RANK2_WINDOW_MS = 550;
    constexpr int64 BOT_INTERRUPT_OFF_RANK_WINDOW_MS = 450;
}

namespace BotRotationDetail
{
    // The most of a cast that may be left as \a bot kicks it: any,
    // or the rank window when the bot is inside a driven run and not
    // in a battleground. \a rank and \a scheduled receive the rank it was read from and
    // whether a rank schedule was in force, for the probe line. Rank 1 waits for the last
    // 800 ms of the cast, rank >= 2 for the last 550 ms, an off-rotation member of the run
    // for the last 450 ms; rank 0 kicks at once, as does every bot outside a run.
    int64 InterruptWindowMs(Unit* bot, uint8& rank, bool& scheduled)
    {
        int64 maxRemainingMs = std::numeric_limits<int32>::max();

        rank = BOT_INTERRUPT_NO_RANK;
        scheduled = false;
        if (Player* const botPlayer = bot->ToPlayer())
        {
            if (!botPlayer->InBattleground() && sBotDungeonMgr->IsDrivingRun(botPlayer))
            {
                rank = sBotRotationMgr->GetInterruptRank(botPlayer);
                scheduled = true;
                if (rank == BOT_INTERRUPT_NO_RANK)
                    maxRemainingMs = BOT_INTERRUPT_OFF_RANK_WINDOW_MS;
                else if (rank == 1)
                    maxRemainingMs = BOT_INTERRUPT_RANK1_WINDOW_MS;
                else if (rank >= 2)
                    maxRemainingMs = BOT_INTERRUPT_RANK2_WINDOW_MS;
                // Rank 0 kicks at once.
            }
        }
        return maxRemainingMs;
    }

    // The victim's current cast an interrupt could stop, already inside the band's
    // `[InterruptLeastMs(), maxRemainingMs]` remaining-time test. This is the
    // same test the interrupt effect itself performs (Spell::EffectInterruptCast): a spell
    // in the CHANNELING state, or one still PREPARING with a cast time, that its own
    // attributes allow interrupting. \a remainingMs receives the cast's remaining time; the
    // returned `Spell*` is the cast instance the claim and the kick line are keyed on.
    Spell* FindInterruptibleCast(Unit* victim, Unit* bot, int64 maxRemainingMs, int64& remainingMs)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* spell = victim->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell)
                continue;

            if ((spell->getState() == SPELL_STATE_CHANNELING
                || (spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0.0f))
                && spell->m_spellInfo->CanBeInterrupted(bot, victim))
            {
                int64 const remaining = int64(spell->GetRemainingCastTime());
                if (remaining < InterruptLeastMs() || remaining > maxRemainingMs)
                    continue;
                remainingMs = remaining;
                return spell;
            }
        }
        return nullptr;
    }

    bool IsCastingInterruptible(Unit* victim, Unit* bot)
    {
        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 const maxRemainingMs = InterruptWindowMs(bot, rank, scheduled);

        int64 remainingMs = 0;
        Spell* const cast = FindInterruptibleCast(victim, bot, maxRemainingMs, remainingMs);
        if (!cast)
            return false;

        // A claimed cast belongs to the bot that already
        // committed a kick to it. The check releases a stale claim (a new cast on the victim,
        // a gone holder, a cast that outlived its remaining time) before answering, so a
        // backup can still take over when the holder never lands its kick.
        // A cast bar in the party's timeline is the assigned kicker's alone.
        int const verdict = sBotRotationMgr->KickAssignVerdict(victim, cast, bot);
        if (verdict == 2)
            return false;
        // An instance with a controller has no claims: its order board answered the verdict.
        if (verdict == 0 && sBotConfig->Rotation.InterruptClaim
            && !sBotRotationMgr->KickOrdersControlled(victim)
            && sBotRotationMgr->InterruptCastIsClaimed(victim, cast, bot))
            return false;

        // The jitter probe, extended with the rank the bot was assigned
        // and the window that rank allowed. It is the acceptance measurement: every kick's
        // remaining time has to sit inside its rank's window, and the windows differ by rank.
        if (scheduled && sBotConfig->Rotation.Debug)
            BotEvent("Combat", "rotation", "interrupt").Bot(bot->ToPlayer()).Str("what", "band_probe").UInt("victim_entry", victim->GetEntry())
                .UInt("remaining_ms", remainingMs).UInt("rank", uint32(rank)).UInt("window_ms", maxRemainingMs).Emit();
        return true;
    }
} // namespace BotRotationDetail

namespace
{

    // Heals that work through a spell script, an areatrigger or a
    // cast-spawned spell the effect set cannot see. Cast spell -> the spell that heals.
    //   361469 Living Flame -> 361509   spell_evoker.cpp:505-520 (spell_evo_living_flame::HandleHitTarget)
    //   355913 Emerald Blossom -> 355916   spell_evoker.cpp:287-296 (at_evo_emerald_blossom::OnRemove)
    //   360995 Verdant Embrace -> 361195   spell_evoker.cpp:714-737 (spell_evo_verdant_embrace, SPELL_EVOKER_VERDANT_EMBRACE_HEAL)
    struct ScriptHealRow { uint32 Spell; uint32 HealSpell; };
    constexpr ScriptHealRow ScriptDrivenHeals[] =
    {
        { 361469, 361509 },
        { 355913, 355916 },
        { 360995, 361195 },
    };
}

namespace BotRotationDetail
{
    bool IsDirectHealingSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_HEAL)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_PCT)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_HEAL);
    }

    SpellInfo const* ScriptHealOf(Player const* healer, SpellInfo const* spellInfo)
    {
        // `spell_pri_prayer_of_mending_dummy`: Prompt Prognosis outside Discipline.
        constexpr uint32 PRAYER_OF_MENDING = 33076, PROMPT_PROGNOSIS = 1246799, PROMPT_PROGNOSIS_HEAL = 1246798, DISCIPLINE_PRIEST = 137032;
        return spellInfo->Id == PRAYER_OF_MENDING && healer->HasAura(PROMPT_PROGNOSIS) && !healer->HasAura(DISCIPLINE_PRIEST)
            ? sSpellMgr->GetSpellInfo(PROMPT_PROGNOSIS_HEAL, DIFFICULTY_NONE) : nullptr;
    }
    // Whether a spell puts health back: the direct-heal effect set
    // `BotRotationMgr::IsHealInFlightOn` tests, plus the heal-over-time aura a
    // HoT rule casts. The load-time guard reads it. It widens
    // by one level: a TRIGGER_SPELL / TRIGGER_MISSILE effect whose triggered
    // spell heals, and the script-driven table above.
    // Load-time guard ONLY: runtime gates (heal swap, heal_not_needed, party-heal loop) must use IsDirectHealingSpell, because dual-purpose spells like Living Flame (361469) would otherwise read as heals.
    bool IsHealSpell(SpellInfo const* spellInfo)
    {
        if (IsDirectHealingSpell(spellInfo))
            return true;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.Effect != SPELL_EFFECT_TRIGGER_SPELL && effect.Effect != SPELL_EFFECT_TRIGGER_MISSILE)
                continue;
            if (!effect.TriggerSpell)
                continue;
            SpellInfo const* triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE);
            if (triggered && IsDirectHealingSpell(triggered))
                return true;
        }

        for (ScriptHealRow const& row : ScriptDrivenHeals)
        {
            if (row.Spell != spellInfo->Id)
                continue;
            SpellInfo const* healInfo = sSpellMgr->GetSpellInfo(row.HealSpell, DIFFICULTY_NONE);
            if (healInfo && IsDirectHealingSpell(healInfo))
                return true;
        }

        return false;
    }
} // namespace BotRotationDetail

namespace
{
    // Defined after the gate enum (it reads `lowest_friend`).
    bool RotationHasHeal(BotRotationDsl::Program const& program);
}

namespace
{
    // The one line of `contrib/bots/rotations/_shared/ready.dsl`, the compiler's default
    // `ready` column - the engine's fallback for a row whose own condition is empty or refused.
    constexpr char const READY_DEFAULT[] = "self_hp_pct >= 80 and self_mana_pct >= 95";
}

BotRotationMgr::BotRotationMgr() : _kickBoard(std::make_unique<BotKickBoard>()) { }
BotRotationMgr::~BotRotationMgr() = default;

BotRotationMgr* BotRotationMgr::instance()
{
    static BotRotationMgr instance;
    return &instance;
}

void BotRotationMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // The compiled default `ready` condition (`contrib/bots/rotations/_shared/ready.dsl`),
    // the fallback of a row whose own `ready` is empty or does not parse.
    {
        std::string error;
        if (!BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", READY_DEFAULT), _defaultReady, error))
        {
            BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "default_ready_does_not_parse").Str("condition", READY_DEFAULT)
                .Str("error", error).Emit();
        }
    }

    CharacterDatabasePreparedStatement* specStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROTATION_SPEC);
    if (PreparedQueryResult specResult = CharacterDatabase.Query(specStmt))
    {
        do
        {
            Field* f = specResult->Fetch();
            _classDefaultSpec[f[0].GetUInt8()] = f[1].GetUInt32();
        } while (specResult->NextRow());
    }

    // `bot_dispel_skip`, the harmful auras the dispel gates and the cast guard never dispel.
    {
        BotRotationDsl::DoNotDispelAuras.clear();
        if (PreparedQueryResult skipResult = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DISPEL_SKIP)))
            do
                BotRotationDsl::DoNotDispelAuras.insert(skipResult->Fetch()[0].GetUInt32());
            while (skipResult->NextRow());
        TC_LOG_INFO("server.loading", ">> Loaded {} bot_dispel_skip rows", BotRotationDsl::DoNotDispelAuras.size());
        BotEvent("Debug", "startup", "dispel_skip").By("framework").UInt("rows", uint32(BotRotationDsl::DoNotDispelAuras.size())).Emit();
    }

    // The strategies and their rotations: `bot_rotation_strategies` carries one
    // **policy** row per strategy (`spec_id = 0`) and one **rotation** row per (strategy, spec),
    // the rotation being the DSL text `BotRotationDsl` parses here - once, at load.
    uint32 dslRotations = 0;
    uint32 dslRules = 0;
    uint32 refusedRotations = 0;
    std::set<std::string> policySeen;

    CharacterDatabasePreparedStatement* strategyStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROTATION_STRATEGIES);
    if (PreparedQueryResult strategyResult = CharacterDatabase.Query(strategyStmt))
    {
        // `ORDER BY name, spec_id` puts each strategy's policy row first, so a rotation row never
        // creates a strategy the policy is then missing from.
        do
        {
            Field* f = strategyResult->Fetch();
            std::string const name = f[0].GetString();
            if (name.empty())
                continue;

            uint32 const specId = f[1].GetUInt32();

            BotStrategy& strategy = _strategies[name];
            if (strategy.Name.empty())
            {
                strategy.Name = name;
                _strategyOrder.push_back(name);
            }

            // The policy is the strategy's own row (`spec_id = 0`): a strategy is described once,
            // not once per spec, and the columns are the ones `bot_rotation_strategies` carries.
            if (specId == 0)
            {
                if (!f[3].IsNull())
                    strategy.Policy.ThreatCeiling = f[3].GetFloat();
                if (!f[4].IsNull())
                    strategy.Policy.ThreatCeilingAoe = f[4].GetFloat();
                strategy.Policy.HoldTankSwing = f[5].GetUInt8() != 0;
                if (!f[6].IsNull())
                    strategy.Policy.WaitForAttackMs = int32(f[6].GetInt32());
                strategy.Policy.OutOfMeleeRotation = f[7].GetUInt8() != 0;
                policySeen.insert(name);
            }
            else
                strategy.OutOfMeleeRotationBySpec[specId] = f[7].GetUInt8() != 0;

            if (!f[8].IsNull())
            {
                std::string const posture = f[8].GetString();
                if (posture == "melee")
                    strategy.RangedPostureBySpec[specId] = false;
                else if (posture == "ranged")
                    strategy.RangedPostureBySpec[specId] = true;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_posture").Str("strategy", name).UInt("spec", specId)
                        .Str("posture", posture).Emit();
                }
            }

            // The row's `posture_from` - the spell its `posture` waits for (NULL: the posture holds always).
            if (!f[9].IsNull())
            {
                uint32 const postureFrom = f[9].GetUInt32();
                if (postureFrom && sSpellMgr->GetSpellInfo(postureFrom, DIFFICULTY_NONE))
                    strategy.PostureFromBySpec[specId] = postureFrom;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_posture_from").Str("strategy", name).UInt("spec", specId)
                        .UInt("posture_from", postureFrom).Emit();
                }
            }

            // The row's `melee_while_aura` - the aura that puts the bot in the melee posture while it carries it, whatever
            // the row's `posture` (NULL: the posture holds always).
            if (!f[12].IsNull())
            {
                uint32 const meleeAura = f[12].GetUInt32();
                if (meleeAura && sSpellMgr->GetSpellInfo(meleeAura, DIFFICULTY_NONE))
                    strategy.MeleeWhileAuraBySpec[specId] = meleeAura;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_melee_while_aura").Str("strategy", name).UInt("spec", specId)
                        .UInt("melee_while_aura", meleeAura).Emit();
                }
            }

            // The row's `boss_melee_from` - the spell that keeps a melee-posture healer in melee during a boss encounter
            // (NULL: a boss encounter puts it in the healer band).
            if (!f[13].IsNull())
            {
                uint32 const bossMeleeFrom = f[13].GetUInt32();
                if (bossMeleeFrom && sSpellMgr->GetSpellInfo(bossMeleeFrom, DIFFICULTY_NONE))
                    strategy.BossMeleeFromBySpec[specId] = bossMeleeFrom;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_boss_melee_from").Str("strategy", name).UInt("spec", specId)
                        .UInt("boss_melee_from", bossMeleeFrom).Emit();
                }
            }

            // The row's `ready` condition, parsed once as one rule (`when <ready> ->
            // noop`). Every row keeps one - the policy row (spec 0) is the spec's fallback - and a row
            // whose text is empty or does not parse is named and plays the compiled default instead.
            {
                std::string const readyText = f[10].IsNull() ? std::string() : f[10].GetString();
                BotRotationDsl::Program ready;
                std::string error = readyText.empty() ? std::string("the column is empty") : std::string();
                if (error.empty() && BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", readyText), ready, error)
                    && ready.Rules().size() == 1)
                    strategy.ReadyBySpec[specId] = std::move(ready);
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "ready_refused").Str("strategy", name).UInt("spec", specId)
                        .Str("ready", readyText).Str("error", error.empty() ? std::string("not one condition") : error).Str("default", READY_DEFAULT).Emit();
                    BotRotationDsl::Program fallback;
                    std::string ignored;
                    if (BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", READY_DEFAULT), fallback, ignored))
                        strategy.ReadyBySpec[specId] = std::move(fallback);
                }
            }

            // The rotation text is parsed first: a policy row's rotation is its own comment block
            // (the compiler keeps a file's `#` lines), so whether a row *carries a rotation* is
            // `program.Empty()`, not "the text is empty".
            BotRotationDsl::Program program;
            std::string const rotation = f[11].GetString();
            if (!rotation.empty())
            {
                std::string error;
                if (!BotRotationDsl::Parse(rotation, program, error))
                {
                    // All-or-nothing per rotation: the line is named, the strategy and the spec are
                    // named, and the rotation is not played at all. A rule the evaluator cannot read
                    // is never a rule that silently reads false.
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "rotation_refused").Str("strategy", name).UInt("spec", specId)
                        .Str("error", error).Emit();
                    ++refusedRotations;
                    continue;
                }
            }

            if (specId == 0)
            {
                if (program.Empty())
                    continue;   // the policy row: comments and no rule

                BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "policy_row_has_rotation").Str("strategy", name).Emit();
                ++refusedRotations;
                continue;
            }

            // A rotation with no rules is a **policy-only row**, not a refusal: `native`'s baseline
            // 100012 carries a header and zero rules (`contrib/bots/rotations/native/100012_*.dsl`),
            // and that empty rotation is the truth about that spec. The row contributes nothing
            // here, so the spec keeps walking the resolution chain (its own strategy's spec 0
            // policy, then the fallback) instead of being served an empty rotation - the difference
            // between "no rotation of its own" and "no rotation at all".
            if (program.Empty())
            {
                BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "no_rule").Str("strategy", name).UInt("spec", specId).Emit();
                continue;
            }

            // The rotation's own spell list, in the shape every other consumer already reads
            // (`HasSpec`, the healer guard): the DSL is the executable rotation,
            // the list is the spells it can cast.
            std::vector<uint32> spellIds;
            program.CollectSpellIds(spellIds);

            std::vector<BotRotationStep>& steps = strategy.StepsBySpec[specId];
            steps.clear();
            for (uint32 spellId : spellIds)
            {
                BotRotationStep step;
                step.SpellId = spellId;
                steps.push_back(step);
            }

            dslRules += uint32(program.Rules().size());
            ++dslRotations;
            program.SetHasInterruptRule(ProgramHasInterruptRule(program));
            strategy.DslBySpec[specId] = std::move(program);
        } while (strategyResult->NextRow());
    }

    for (auto const& strategyEntry : _strategies)
        if (policySeen.find(strategyEntry.first) == policySeen.end())
        {
            BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "no_policy_row").Str("strategy", strategyEntry.first).Emit();
        }

    // The config default, resolved against what is loaded: a name `bot_rotation_strategies`
    // does not carry (the table is empty, a typo, an older data set) falls back to
    // the first strategy rather than leaving every bot without a rotation.
    std::string configured = sBotConfig->Rotation.Strategy;
    TrimLowerInPlace(configured);
    if (!configured.empty() && _strategies.find(configured) != _strategies.end())
        _defaultStrategy = configured;
    else if (!_strategyOrder.empty())
        _defaultStrategy = _strategyOrder.front();

    // One line per strategy: what the strategy is, and how much of it there is.
    // The policy is printed verbatim because it is what the two strategies are
    // A/B'd on, and the rotation sizes are what says a strategy is not a stub.
    for (std::string const& name : _strategyOrder)
    {
        BotStrategy const& strategy = _strategies[name];
        uint32 const specs = uint32(strategy.StepsBySpec.size());
        uint32 const rows = [&strategy]
        {
            uint32 count = 0;
            for (auto const& specEntry : strategy.StepsBySpec)
                count += uint32(specEntry.second.size());
            return count;
        }();

        BotEvent("Debug", "startup", "rotation_strategy").By("framework").Str("strategy", name).Bool("config_default", name == _defaultStrategy)
            .UInt("steps", rows).UInt("specs", specs).Str("policy", DescribeStrategyPolicy(strategy.Policy)).Emit();
    }

    uint32 rotationCount = 0;
    uint32 stepCount = 0;
    for (auto const& strategyEntry : _strategies)
        for (auto const& specEntry : strategyEntry.second.StepsBySpec)
        {
            ++rotationCount;
            stepCount += uint32(specEntry.second.size());
        }

    BotEvent("Debug", "startup", "rotation_manager").By("framework").UInt("strategies", _strategies.size()).UInt("spec_rotations", rotationCount)
        .UInt("steps", stepCount).UInt("class_defaults", _classDefaultSpec.size()).UInt("dsl_rotations", dslRotations)
        .UInt("dsl_rules", dslRules).UInt("refused", refusedRotations).Str("default_strategy", _defaultStrategy).Emit();

    // The role -> spec map is derived from `ChrSpecialization.db2` + the class
    // defaults + the compiled rotations, so print it once: a
    // role a class cannot fill has no entry by construction, and which spec a tie
    // picked (priest healer, warrior damage) is otherwise only visible per bot,
    // per assignment, at runtime.
    std::string roleMap;
    for (uint32 charClass = 1; charClass < MAX_CLASSES; ++charClass)
    {
        std::string perClass;
        for (uint8 lfgRole : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
        {
            uint32 const specId = GetRoleSpec(uint8(charClass), lfgRole);
            if (!specId)
                continue;

            if (!perClass.empty())
                perClass.append("|");
            perClass.append(Trinity::StringFormat("{}->{}", lfg::GetRolesString(lfgRole), GetSpecName(specId)));
        }

        if (perClass.empty())
            continue;

        if (!roleMap.empty())
            roleMap.append(", ");
        roleMap.append(Trinity::StringFormat("{}:{}", charClass, perClass));
    }

    BotEvent("Debug", "startup", "role_spec_map").By("framework").Str("map", roleMap).Emit();

    // A spec `GetRoleSpec` can seat as the party's healer but
    // whose rotation carries no heal rule is a healer that does nothing. The live
    // case was a holy paladin whose rotation was a stale clone (the compiler emits
    // it, so a stack that imported an older `rotations.sql` had the SBA damage
    // buttons and none of the heals): it is seated, follows the party and casts
    // no heal all run, which nothing else in the log names - the healer's own
    // "heals nothing: ..." line is only reached from a rule that exists. One line
    // per offending spec, at load, so the hole is loud before a run depends on
    // it. A class that cannot fill the healer role at all has no spec here to warn
    // about (`GetRoleSpec` returns 0 for it by construction).
    for (uint32 charClass = 1; charClass < MAX_CLASSES; ++charClass)
    {
        uint32 const specId = GetRoleSpec(uint8(charClass), uint8(lfg::PLAYER_ROLE_HEALER));
        if (!specId)
            continue;

        BotStrategy const* const owner = FindRotationStrategy(specId);
        if (!owner)
            continue;

        auto const rotation = owner->StepsBySpec.find(specId);
        BotRotationDsl::Program const* const program = owner->DslFor(specId);
        if (program && RotationHasHeal(*program))
            continue;

        BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "healer_without_heal_rule").Str("spec_name", GetSpecName(specId))
            .UInt("class", charClass).UInt("spec", specId).Str("rotation", owner->Name)
            .UInt("steps", rotation == owner->StepsBySpec.end() ? 0 : uint32(rotation->second.size())).Emit();
    }
}

BotRotationState* BotRotationMgr::FindState(Player const* bot)
{
    if (!bot)
        return nullptr;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    return ai ? &ai->RotationState() : nullptr;
}

BotRotationState& BotRotationMgr::StateFor(Player const* bot)
{
    if (BotRotationState* const state = FindState(bot))
        return *state;

    // Never reached on the tick path (`UpdateBot` is called from `BotAI::UpdateAI` only); a
    // caller without a `BotAI` (a generated bot before its AI is attached, a charmed bot) gets a
    // state that remembers nothing, i.e. the answers of a bot that has just logged in.
    thread_local BotRotationState scratch;
    scratch.Reset();
    return scratch;
}

void BotRotationMgr::StopBot(ObjectGuid guid)
{
    // The per-bot state lives on the bot's `BotAI` and dies with it on logout; a bot
    // stopped while it is still in the world is reset here, which is what erasing its entries
    // from the per-bot maps did. Called on the world thread (`BotMgr` logout), outside the map
    // update, so touching this bot's state is not a race with its tick.
    if (Player* const player = ObjectAccessor::FindConnectedPlayer(guid))
        if (BotRotationState* const state = FindState(player))
        {
            // The reset drops the pending checks; each says so rather than leaving its cast line open.
            for (PendingCast const& pending : state->PendingCasts)
                BotEvent("Combat", "rotation", "cast_unverified").Bot(player).UInt("spell", pending.SpellId).Str("site", pending.Site)
                    .Str("why", "dropped_unchecked_bot_stopped").Emit();
            state->Reset();
        }

    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        _resurrectSpells.erase(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        _predictLogged.erase(guid);
    }
    // The rank, a step-in walk and the kick engage clock end with the session: in the process-wide kick board and in
    // every instance controller's (the bot may have left its instance already).
    {
        std::lock_guard<std::mutex> lock(_interruptMutex);
        _kickBoard->EraseBot(guid);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (lock.Owns())
            controller->KickBoard().EraseBot(guid);
    }
}

std::size_t BotRotationMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::size_t left = 0;
    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        left += _resurrectSpells.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        left += _predictLogged.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_interruptMutex);
        left += _kickBoard->CountBot(guid);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (lock.Owns())
            left += controller->KickBoard().CountBot(guid);
    }
    {
        std::shared_lock<std::shared_mutex> lock(_storedMutex);
        kept = _storedRotation.count(guid) + _storedStrategy.count(guid);
    }
    return left;
}

namespace
{
    // The target kinds a heal can land on: the two party selectors the engine
    // resolves (`party_member`'s tank-first/lowest-health pick and `lowest_ally`)
    // and `self`. Everything else aims at an enemy and cannot heal a member.
    bool IsFriendlyHealTargetKind(BotRotationDsl::TargetKind target)
    {
        return target == BotRotationDsl::TargetKind::Self
            || target == BotRotationDsl::TargetKind::PartyMember
            || target == BotRotationDsl::TargetKind::LowestAlly;
    }

    // Whether a rotation carries a rule that can heal a party member: a rule whose
    // action casts a heal at a friendly selector. A spec
    // `GetRoleSpec` can seat as the party's healer without one casts nothing but
    // damage when it is seated, which is the holy-paladin failure the load-time
    // guard names.
    bool RotationHasHeal(BotRotationDsl::Program const& program)
    {
        for (BotRotationDsl::Rule const& rule : program.Rules())
        {
            BotRotationDsl::Action const& action = rule.Action;
            if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
                continue;

            SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
            if (!spellInfo || !IsHealSpell(spellInfo))
                continue;

            if (IsFriendlyHealTargetKind(action.Target))
                return true;

            // `lowest_friend` is a pointer gate (ParseTarget stores it on TargetExpr and leaves Target None; a member, never an enemy), so a heal at
            // it counts like `lowest_ally`.
            if (action.TargetExpr
                && ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_LowestFriend))
                return true;
        }

        return false;
    }
}
namespace BotRotationDetail
{

bool InterferenceRefuses(Player* bot, Unit const* target)
{
    BotAI const* const ai = bot ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return ai && target && target != bot && ai->InterferenceRefuses(target);
}

// Whether a DSL expression mentions \a gate anywhere in its tree. The
// interrupt rank list is built from the rotation's *action targets*, and `kick_target`/
// `interruptible_caster` are pointer gates carried on the action's `TargetExpr`.
bool ExprReferencesGate(BotRotationDsl::Expr const& expr, uint32 gate)
{
    return expr.ReferencesGate(gate);
}

bool ExprAsksGate(BotRotationDsl::Expr const& expr, uint32 gate, bool negated)
{
    if (!expr.ReferencesGate(gate))
        return false;
    if (expr.Type == BotRotationDsl::Expr::Kind::Gate && expr.Gate == gate)
        return !negated;

    bool const inner = negated != (expr.Type == BotRotationDsl::Expr::Kind::Not);
    return std::any_of(expr.Args.begin(), expr.Args.end(), [&](BotRotationDsl::Expr const* arg) { return arg && ExprAsksGate(*arg, gate, inner); });
}
} // namespace BotRotationDetail

bool BotRotationMgr::RotationHasInterrupt(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return false;

    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    return program && program->HasInterruptRule();
}

bool BotRotationMgr::ProgramHasInterruptRule(BotRotationDsl::Program const& program)
{
    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Target == BotRotationDsl::TargetKind::Interruptible
            || action.Target == BotRotationDsl::TargetKind::Kick)
            return true;

        for (BotRotationDsl::TargetKind const kind : action.Chain)
            if (kind == BotRotationDsl::TargetKind::Interruptible
                || kind == BotRotationDsl::TargetKind::Kick)
                return true;

        if (action.TargetExpr
            && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_InterruptibleCaster)
                || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_KickTarget)))
            return true;

        // The native strategy writes its kick as `-> cast 6552 victim`
        // with `interruptible_caster` in the *condition*, not the action's target. The rank
        // source has to count it too, or a native-strategy party is never ranked and every
        // native bot kicks at once.
        if (rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_InterruptibleCaster))
            return true;
    }

    return false;
}
namespace BotRotationDetail
{

// Whether \a rule is an interrupt rule - an action whose target is
// `interruptible`/`kick`, or whose action target or condition carries the
// `interruptible_caster` pointer gate (the native strategy's shape). Only such a rule takes a
// claim, and only when its cast is really issued.
bool RuleIsInterruptAction(BotRotationDsl::Rule const& rule)
{
    BotRotationDsl::Action const& action = rule.Action;
    if (action.Target == BotRotationDsl::TargetKind::Interruptible
        || action.Target == BotRotationDsl::TargetKind::Kick)
        return true;

    for (BotRotationDsl::TargetKind const kind : action.Chain)
        if (kind == BotRotationDsl::TargetKind::Interruptible
            || kind == BotRotationDsl::TargetKind::Kick)
            return true;

    if (action.TargetExpr
        && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_InterruptibleCaster)
            || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_KickTarget)))
        return true;

    return rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_InterruptibleCaster);
}
} // namespace BotRotationDetail

SpellInfo const* BotRotationMgr::ReadyKickSpell(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return nullptr;
    BotPerf::Scope const perfKick(BotPerf::Id::RotationKickSpell);
    for (uint32 const index : program->InterruptRules())
    {
        BotRotationDsl::Rule const& rule = program->Rules()[index];
        if (!rule.Action.SpellId)
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (info && bot->HasSpell(info->Id) && bot->GetSpellHistory()->IsReady(info))
            return info;
    }
    SpellInfo const* const petKick = BotRotationDetail::PetKickOf(bot);
    return petKick && bot->GetPet()->GetSpellHistory()->IsReady(petKick) ? petKick : nullptr;
}

SpellInfo const* BotRotationMgr::KickSpellOf(Player* bot, uint32& cooldownLeftMs, uint32& cooldownMs) const
{
    cooldownLeftMs = 0;
    cooldownMs = 0;
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return nullptr;
    BotPerf::Scope const perfKick(BotPerf::Id::RotationKickSpell);
    SpellInfo const* best = nullptr;
    for (uint32 const index : program->InterruptRules())
    {
        BotRotationDsl::Rule const& rule = program->Rules()[index];
        if (!rule.Action.SpellId)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(info->Id))
            continue;
        uint32 left = uint32(std::max<int64>(0, bot->GetSpellHistory()->GetRemainingCooldown(info).count()));
        // An aura that refuses the interrupt (a roll, a channel that disables casting) holds it until it ends.
        if (bot->IsCastingDisabledFor(info))
            for (AuraEffect const* const lock : bot->GetAuraEffectsByType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES))
                left = std::max(left, uint32(std::max(0, lock->GetBase()->GetDuration())));
        if (!best || left < cooldownLeftMs)
        {
            best = info;
            cooldownLeftMs = left;
            cooldownMs = std::max<uint32>({ info->RecoveryTime, info->CategoryRecoveryTime, 1000u });
        }
    }
    if (SpellInfo const* const petKick = BotRotationDetail::PetKickOf(bot))
    {
        uint32 const left = uint32(std::max<int64>(0, bot->GetPet()->GetSpellHistory()->GetRemainingCooldown(petKick).count()));
        if (BotKickPlan::PetKicks(best != nullptr, cooldownLeftMs, left))
        {
            best = petKick;
            cooldownLeftMs = left;
            cooldownMs = std::max<uint32>({ petKick->RecoveryTime, petKick->CategoryRecoveryTime, 1000u });
        }
    }
    return best;
}

bool BotRotationMgr::InterruptKickReady(Player* bot) const
{
    return ReadyKickSpell(bot) != nullptr;
}

BotBoardRef<BotKickBoard> BotRotationMgr::KickBoardOf(WorldObject const* object) const
{
    return BotBoardRef<BotKickBoard>(BotControllerRef::OfObject(object), &BotInstanceController::KickBoard, _interruptMutex, *_kickBoard);
}

void BotRotationMgr::ClaimInterruptCast(Player* bot, Unit* victim, Spell* cast, int64 remainingMs)
{
    if (!bot || !victim || !cast || cast->m_castId.IsEmpty())
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);
    std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims = board->InterruptClaims;

    // The assignment already holds this cast for this bot; keep its record.
    if (auto const existing = claims.find(victim->GetGUID());
        existing != claims.end() && existing->second.CastId == cast->m_castId && existing->second.Holder == bot->GetGUID())
        return;

    BotKickBoard::InterruptClaim& claim = claims[victim->GetGUID()];
    claim = BotKickBoard::InterruptClaim();
    claim.CastId = cast->m_castId;
    claim.VictimEntry = victim->GetEntry();
    claim.VictimGuidCounter = victim->GetGUID().GetCounter();
    claim.SpellId = cast->m_spellInfo ? cast->m_spellInfo->Id : 0;
    claim.Holder = bot->GetGUID();
    claim.HolderName = bot->GetName();
    claim.ExpireMs = getMSTime() + uint32(std::max<int64>(0, remainingMs)) + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
    // A new cast instance is a new claim: the skip throttle of the old one does not carry over.
    claim.SkipLogged.clear();
}

void BotRotationMgr::MarkInterruptClaimKicked(Unit* victim)
{
    if (!victim)
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);

    auto itr = board->InterruptClaims.find(victim->GetGUID());
    if (itr == board->InterruptClaims.end())
        return;

    itr->second.KickIssuedMs = getMSTime();
}

bool BotRotationMgr::InterruptInjectMiss(ObjectGuid castId, int64 remainingMs)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (castId.IsEmpty())
        return false;

    // One shot per cast instance: the first taker simulates the miss, a later taker really casts.
    if (_interruptInjected.find(castId) != _interruptInjected.end())
        return false;

    _interruptInjected[castId] = getMSTime() + uint32(std::max<int64>(0, remainingMs))
        + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
    return true;
}

bool BotRotationMgr::InterruptCastIsClaimed(Unit* victim, Spell* cast, Unit* asker)
{
    if (!victim || !cast || !asker || !asker->ToPlayer())
        return false;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);
    std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims = board->InterruptClaims;

    auto itr = claims.find(victim->GetGUID());
    if (itr == claims.end())
        return false;

    BotKickBoard::InterruptClaim& claim = itr->second;

    auto release = [&](char const* reason)
    {
        BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", claim.VictimEntry)
            .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName)
            .Str("reason", reason).Emit();
        claims.erase(itr);
    };

    // The enemy is not casting that instance any more (it finished, was interrupted, or a new
    // cast began): the claim is spent, and a backup may kick whatever is being cast now.
    if (claim.CastId != cast->m_castId)
    {
        release("cast-ended");
        return false;
    }

    // The holder's accepted kick has not stopped the cast after
    // the grace - the kick missed / was dodged / resisted. Free the claim so a backup can take it;
    // the holder is excluded (it must not immediately re-kick the cast it just spent, and it is
    // answered below as the current holder). The cast is still the claim's instance (checked above).
    if (claim.KickIssuedMs != 0
        && GetMSTimeDiffToNow(claim.KickIssuedMs) >= BOT_INTERRUPT_CLAIM_MISS_GRACE_MS
        && claim.Holder != asker->GetGUID())
    {
        // This asker yields the stale claim exactly as it would a live one, so the skip is logged
        // (it is the asker's own `interrupt-claim-skip`) before the release that follows it.
        if (claim.SkipLogged.insert(asker->GetGUID()).second)
            BotEvent("Combat", "rotation", "interrupt").Bot(asker->ToPlayer()).Str("what", "claim_skip").UInt("victim_entry", claim.VictimEntry)
                .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName).Emit();
        release("kick-missed");
        return false;
    }

    // Safety net: the cast outlived its own remaining time, so nothing is left to interrupt.
    if (GetMSTimeDiffToNow(claim.ExpireMs) < 0x7FFFFFFFu)
    {
        release("expired");
        return false;
    }

    // The holder is gone (dead, despawned, logged out): its kick is not coming.
    Player* const holder = ObjectAccessor::FindConnectedPlayer(claim.Holder);
    if (!holder || !holder->IsAlive())
    {
        release("holder-gone");
        return false;
    }

    // The claimer already committed its own kick to this cast: it must not kick it twice.
    if (claim.Holder == asker->GetGUID())
        return true;

    // One line per (claim, bot): the predicate is evaluated every tick, and the interesting
    // fact is that this bot yielded, not how many ticks it kept yielding.
    if (claim.SkipLogged.insert(asker->GetGUID()).second)
        BotEvent("Combat", "rotation", "interrupt").Bot(asker->ToPlayer()).Str("what", "claim_skip").UInt("victim_entry", claim.VictimEntry)
            .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName).Emit();

    return true;
}

void BotRotationMgr::ReleaseInterruptClaim(Unit* victim, char const* reason)
{
    if (!victim)
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);

    auto itr = board->InterruptClaims.find(victim->GetGUID());
    if (itr == board->InterruptClaims.end())
        return;

    BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
        .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
        .Str("holder", itr->second.HolderName).Str("reason", reason).Emit();
    board->InterruptClaims.erase(itr);
}

namespace
{
    void ReleaseExpiredClaims(std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims)
    {
        for (auto itr = claims.begin(); itr != claims.end();)
        {
            if (GetMSTimeDiffToNow(itr->second.ExpireMs) >= 0x7FFFFFFFu)   // still in the future
            {
                ++itr;
                continue;
            }

            BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
                .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
                .Str("holder", itr->second.HolderName).Str("reason", "expired").Emit();
            itr = claims.erase(itr);
        }
    }
}

void BotRotationMgr::ReleaseStaleInterruptClaims(Player* bot)
{
    // Once per world tick per board: the sweep reads no bot, so every later bot of the same tick finds the same board.
    // The board of the bot's instance, then the process-wide one (its own lock, taken after the controller's is let go).
    uint32 const tickMs = GameTime::GetGameTimeMS();
    if (BotControllerRef controller = BotControllerRef::OfObject(bot))
    {
        BotKickBoard& board = controller->KickBoard();
        if (board.ClaimsSweptMs != tickMs)
        {
            board.ClaimsSweptMs = tickMs;
            ReleaseExpiredClaims(board.InterruptClaims);
        }
    }

    if (_globalClaimsSweptMs.load(std::memory_order_relaxed) == tickMs)
        return;
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (_kickBoard->ClaimsSweptMs == tickMs)
        return;
    _kickBoard->ClaimsSweptMs = tickMs;
    _globalClaimsSweptMs.store(tickMs, std::memory_order_relaxed);
    ReleaseExpiredClaims(_kickBoard->InterruptClaims);

    // The fault injector's one-shot book is bounded the same way.
    for (auto itr = _interruptInjected.begin(); itr != _interruptInjected.end();)
    {
        if (GetMSTimeDiffToNow(itr->second) >= 0x7FFFFFFFu)   // still in the future
        {
            ++itr;
            continue;
        }
        itr = _interruptInjected.erase(itr);
    }
}

uint8 BotRotationMgr::GetInterruptRank(Player const* bot) const
{
    BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
    return board->OfMember(bot->GetGUID()).InterruptRank.value_or(BOT_INTERRUPT_NO_RANK);
}

void BotRotationMgr::RefreshInterruptRanks(Player* bot)
{
    BotRotationState& state = StateFor(bot);
    Group* const group = bot->GetGroup();
    if (!group)
    {
        // Only a member's refresh writes a rank: a bot that has been erased since it left its group holds none.
        if (state.InterruptRankMayHold)
        {
            BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
            board->EraseRank(bot->GetGUID());
            if (board.Controlled())
            {
                std::lock_guard<std::mutex> interruptLock(_interruptMutex);
                _kickBoard->EraseRank(bot->GetGUID());
            }
            state.InterruptRankMayHold = false;
        }
        return;
    }
    state.InterruptRankMayHold = true;

    // The schedule is a property of a driven run, and only ever a PvE one: a
    // battleground is never the family's `pve_order`, so its members keep the
    // window.
    bool const inRun = !bot->InBattleground() && sBotDungeonMgr->IsDrivingRun(bot);

    // Every member of a party ticks in the same map update: the first member's refresh of a world tick writes the
    // party's ranks, and a member with the same run state in the same tick would write the same ones.
    uint32 const tickMs = GameTime::GetGameTimeMS();
    {
        BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
        std::pair<uint32, bool>& stamp = board->Parties[group->GetGUID()].RankRefreshed;
        if (stamp.first == tickMs && stamp.second == inRun)
            return;
        if (board->Parties.size() > 4096)
            board->Parties.clear();
        else
            stamp = { tickMs, inRun };
    }

    std::vector<Player*> members;
    std::vector<ObjectGuid> capable;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld())
            continue;

        members.push_back(member);
        if (inRun && RotationHasInterrupt(member))
            capable.push_back(member->GetGUID());
    }

    // The ranks are cross-bot (this bot's tick writes its party members' entries), so
    // the writes below hold the kick board's lock - only after the rotation lookups above, which do not.
    BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
    if (!inRun)
    {
        for (Player* const member : members)
            board->EraseRank(member->GetGUID());
        board->EraseRank(bot->GetGUID());
        return;
    }

    // Stable order by guid, so the schedule cannot change between ticks.
    std::sort(capable.begin(), capable.end(), [](ObjectGuid const& a, ObjectGuid const& b)
    {
        return a.GetRawValue(0) < b.GetRawValue(0);
    });

    std::set<ObjectGuid> ranked;
    for (size_t i = 0; i < capable.size(); ++i)
    {
        board->Members[capable[i]].InterruptRank = uint8(i);
        ranked.insert(capable[i]);
    }

    for (Player* const member : members)
        if (!ranked.count(member->GetGUID()))
            board->Members[member->GetGUID()].InterruptRank = BOT_INTERRUPT_NO_RANK;
}
