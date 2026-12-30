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

#include "BotThreatPictures.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotAreaReach.h"
#include "BotEncounterBoss.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotWakeGate.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "ThreatManager.h"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <vector>

using namespace BotAIDetail;
using namespace BotThreatPicture;

namespace
{
    /// A hit this long after a cast lands is still its own: triggered strikes and procs follow at once.
    constexpr uint32 CAST_HITS_MS = 900;
    /// What strikes a swing's target this long after it belongs to the swing.
    constexpr uint32 SWING_HITS_MS = 100;
    /// The picture is built anew after this.
    constexpr uint32 BUILD_MS = 100;
    /// A refusal is written again after this, and a cast within it is the one chosen instead.
    constexpr uint32 ROW_MS = 1500;
    /// How long a member's kept back damage counts for the tank.
    constexpr uint32 WANTED_MS = 2000;
    /// Effects that go on without a cast are expected to strike again for this long after their last strike.
    constexpr uint32 RUNNING_MS = 4000;
    /// How far procs and script strikes that no spell effect shows reach round their target, at the least and at the most.
    constexpr float BESIDE_YD = 8.0f;
    constexpr float BESIDE_MAX_YD = 30.0f;

    /// What the casts of each specialization do, in shares of the caster's power, over all parties since the start. Its swings have no spell (0).
    struct CastModel
    {
        Learned Target;
        Learned Beside;
        Learned ReachYd;            // how far from the target it strikes
    };
    std::shared_mutex ModelLock;
    std::map<std::pair<uint32, uint32>, CastModel> Models;   // bot-state: static, no member in it

    float PowerOf(Player const* bot)
    {
        return std::max({ 1.0f, bot->GetTotalAttackPowerValue(BASE_ATTACK), float(bot->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL)) });
    }

    uint32 SpecOf(Player const* bot)
    {
        return uint32(bot->GetPrimarySpecialization());
    }

    std::optional<CastModel> ModelOf(uint32 spec, uint32 spell)
    {
        std::shared_lock<std::shared_mutex> guard(ModelLock);
        auto const at = Models.find({ spec, spell });
        return at == Models.end() ? std::nullopt : std::optional(at->second);
    }

    void Learn(BotThreatCast& cast)
    {
        if (cast.Spell && (cast.OnTarget > 0.0f || cast.Beside > 0.0f))
        {
            std::unique_lock<std::shared_mutex> guard(ModelLock);
            CastModel& model = Models[{ cast.Spec, cast.Spell }];
            model.Target.Note(cast.OnTarget / cast.Power);
            model.Beside.Note(cast.Beside / cast.Power);
            if (cast.Beside > 0.0f)
                model.ReachYd.Note(cast.BesideYd);
        }
        cast = BotThreatCast();
    }

    /// The swing of the moment, once its strikes are over.
    void LearnSwing(Player const* bot, BotThreatRunning& running)
    {
        if (running.Swing > 0.0f)
        {
            std::unique_lock<std::shared_mutex> guard(ModelLock);
            Models[{ SpecOf(bot), 0 }].Target.Note(running.Swing / PowerOf(bot));
        }
        running.Swing = 0.0f;
    }

    /// The damage spells of the classes by family and name: a script casts the one that shares its ability's name.
    std::map<std::pair<uint32, std::string>, std::vector<uint32>> const& DamageNames()
    {
        static std::map<std::pair<uint32, std::string>, std::vector<uint32>> const names = []
        {
            std::map<std::pair<uint32, std::string>, std::vector<uint32>> found;
            sSpellMgr->ForEachSpellInfoWithEffect({ SPELL_EFFECT_SCHOOL_DAMAGE }, [&](SpellInfo const* info)
            {
                if (info->SpellFamilyName == SPELLFAMILY_GENERIC || info->Difficulty != DIFFICULTY_NONE || !info->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                    return;
                if (char const* const name = info->SpellName ? (*info->SpellName)[LOCALE_enUS] : nullptr; name && *name)
                    found[{ uint32(info->SpellFamilyName), name }].push_back(info->Id);
            });
            return found;
        }();
        return names;
    }

    /// Whether the data of \a info show that it reaches creatures beside its target.
    bool ReachesOthers(SpellInfo const* info)
    {
        return std::ranges::any_of(info->GetEffects(), [](SpellEffectInfo const& effect) { return effect.IsEffect() && (effect.ChainTargets > 1 || effect.IsTargetingArea()); });
    }

    /// The direct damage of \a info by its effects and by those of the spells it sets off, for a cast nobody has been seen to make yet. One whose
    /// effects hold no damage is a script's: the hardest damage spell of its name counts.
    float Computed(Player* bot, Unit* target, SpellInfo const* info, bool triggers = true)
    {
        float amount = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                amount += float(std::max(0, bot->SpellDamageBonusDone(target, info, effect.CalcValue(bot, nullptr, target), SPELL_DIRECT_DAMAGE, effect)));
            else if (triggers && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, bot->GetMap()->GetDifficultyID()))
                    amount += Computed(bot, target, triggered, false);
        if (amount > 0.0f || !triggers || !info->SpellName)
            return amount;
        char const* const name = (*info->SpellName)[LOCALE_enUS];
        if (auto const named = DamageNames().find({ uint32(info->SpellFamilyName), name ? name : "" }); named != DamageNames().end())
            for (uint32 const spell : named->second)
                if (SpellInfo const* const scripted = spell != info->Id ? sSpellMgr->GetSpellInfo(spell, bot->GetMap()->GetDifficultyID()) : nullptr)
                    amount = std::max(amount, Computed(bot, target, scripted, false));
        return amount;
    }

    /// `Computed` as a critical strike: what the first cast of an ability may do.
    float ComputedCrit(Player* bot, Unit* target, SpellInfo const* info)
    {
        return float(Unit::SpellCriticalDamageBonus(bot, info, uint32(Computed(bot, target, info)), target));
    }

    /// The threat a cast adds on its target (\a beside: on another creature it reaches). At least one: any damage turns a creature nobody has struck.
    /// With \a most it is counted at the most it has done.
    float Adds(Player* bot, Unit* target, SpellInfo const* info, bool beside, bool most = false)
    {
        if (!info)
            return 1.0f;
        std::optional<CastModel> const model = ModelOf(SpecOf(bot), info->Id);
        Learned const* const learned = model ? (beside ? &model->Beside : &model->Target) : nullptr;
        float const damage = learned && learned->Count ? (most ? learned->Most() : learned->Next()) * PowerOf(bot) : ComputedCrit(bot, target, info);
        // As the core weighs it (`ThreatManager::CalculateModifiedThreat`).
        SpellThreatEntry const* const entry = sSpellMgr->GetSpellThreatEntry(info->Id);
        return std::max(1.0f, damage * (entry ? entry->pctMod : 1.0f) * bot->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_THREAT, info->GetSchoolMask()));
    }

    float RunningAdds(Player const* bot)
    {
        BotAI* const ai = dynamic_cast<BotAI*>(const_cast<Player*>(bot)->GetAI());
        BotThreatRunning const* const running = ai ? &ai->ThreatRunning() : nullptr;
        return running && running->AtMs && getMSTimeDiff(running->AtMs, getMSTime()) < RUNNING_MS ? running->Most : 0.0f;
    }

    struct Reader
    {
        BotRunRef Entry;
        Picture* Shown = nullptr;
        Member* Me = nullptr;

        explicit Reader(Player* bot) : Entry(BotRunRef::OfBot(bot->GetGUID()))
        {
            if (!Entry.Member() || !Entry || Entry->MapId != bot->GetMapId() || !Entry->Threat.BuiltMs)
                return;
            Shown = &Entry->Threat;
            Me = Shown->FindMember(bot->GetGUID());
            if (!Me || std::ranges::none_of(Shown->Members, &Member::Tank))
                Shown = nullptr;
        }
        explicit operator bool() const { return Shown != nullptr; }
    };

    Strike StrikeOf(Picture const& picture, Foe const& foe, Member const& me, Player* bot, Creature* creature, float adds, float landSec)
    {
        uint32 const now = getMSTime();
        Strike strike;
        bool const shown = &foe >= picture.Foes.data() && &foe < picture.Foes.data() + picture.Foes.size();
        strike.Mine = (shown ? picture.ThreatOf(foe, me) : 0.0f) + InFlight(me, foe.Guid, picture.BuiltMs);
        strike.Adds = adds;
        strike.LandSec = landSec;
        strike.Melee = creature->IsWithinMeleeRange(bot);
        strike.Own = foe.Victim == bot->GetGUID();
        if (foe.LeftMs)
            strike.LeftMs = std::min(getMSTimeDiff(foe.LeftMs, now), foe.TankGainMs ? getMSTimeDiff(foe.TankGainMs, now) : std::numeric_limits<uint32>::max());
        return strike;
    }

    float BlowShare(Player* bot, Creature* creature)
    {
        float reachYd = 0.0f;
        return BotRotationMgr::BlowOf(creature, bot, reachYd) / float(std::max<uint64>(bot->GetHealth(), 1));
    }

    float LandSec(Player* bot, Unit* target, SpellInfo const* info)
    {
        float const flight = info->Speed > 0.0f && !info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC) ? bot->GetDistance(target) / info->Speed : info->LaunchDelay;
        return float(info->CalcCastTime()) / 1000.0f + flight;
    }

    /// What the swings of \a bot add on \a creature beside a cast until the creature looks again whom it attacks. Each is judged by itself too (`Holds`).
    float SwingsBeside(Member const& me, Player* bot, Creature* creature, float landSec)
    {
        if (bot->GetVictim() != creature || !bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING) || !bot->IsWithinMeleeRange(creature))
            return 0.0f;
        float const intervalSec = std::max(0.5f, float(bot->GetBaseAttackTime(BASE_ATTACK)) * bot->m_modAttackSpeedPct[BASE_ATTACK] / 1000.0f);
        return me.Light * (bot->haveOffhandWeapon() ? 2.0f : 1.0f) * (landSec + LOOKS_SEC) / intervalSec;
    }

    /// Whether a tank of the party has its taunt ready and \a creature in its reach.
    bool TauntStandsReady(Player* bot, Picture const& picture, Creature* creature)
    {
        return std::ranges::any_of(picture.Members, [&](Member const& member)
        {
            Player* const tank = member.Tank ? ObjectAccessor::GetPlayer(*bot, member.Guid) : nullptr;
            uint32 const taunt = tank ? sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt) : 0;
            SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
            return info && tank->GetSpellHistory()->IsReady(info) && tank->IsWithinDistInMap(creature, info->GetMaxRange(false, tank)) && tank->IsWithinLOSInMap(creature);
        });
    }

    void KeepBack(Foe& foe, float adds)
    {
        uint32 const now = getMSTime();
        if (!foe.LeftMs)
            foe.LeftMs = now ? now : 1;
        foe.Wanted = foe.WantedMs && getMSTimeDiff(foe.WantedMs, now) < WANTED_MS ? std::max(foe.Wanted, adds) : adds;
        foe.WantedMs = now ? now : 1;
    }

    void WriteRefusal(Picture const& picture, Member& me, Foe const& foe, Player* bot, Creature* creature, Strike const& strike, float most, uint32 spell,
        char const* kind, uint32 turned, std::size_t struck, float blows)
    {
        uint32 const now = getMSTime();
        me.Refused = foe.Guid;
        me.RefusedSpell = spell;
        me.RefusedMs = now ? now : 1;
        if (me.RowMs && getMSTimeDiff(me.RowMs, now) < ROW_MS)
            return;
        me.RowMs = now ? now : 1;
        BotEvent("Combat", "target", "threat_kept").Bot(bot).Str("kind", kind).UInt("spell", spell).Str("target", creature->GetName()).UInt("entry", foe.Entry)
            .Str("target_guid", foe.Guid.ToString()).Real("adds", strike.Adds).Real("most", most).Real("mine", strike.Mine).Real("room", Room(foe, strike)).Real("tank", foe.TankThreat)
            .Real("tank_per_sec", foe.TankPerSec).Real("land_s", strike.LandSec).UInt("turned", turned).UInt("struck", uint32(struck)).Real("blow_share", blows).UInt("left_ms", strike.LeftMs)
            .UInt("foes", uint32(picture.Foes.size())).Emit();
    }

    /// Hands the member's next threat to the tank where it has the spell for it (Tricks of the Trade, Misdirection).
    void HandOver(Player* bot, Picture const& picture)
    {
        static constexpr std::array<uint32, 2> TRANSFERS = { 57934, 34477 };
        for (uint32 const spell : TRANSFERS)
        {
            SpellInfo const* const info = bot->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, bot->GetMap()->GetDifficultyID()) : nullptr;
            if (!info || !bot->GetSpellHistory()->IsReady(info))
                continue;
            for (Member const& member : picture.Members)
                if (Player* const tank = member.Tank ? ObjectAccessor::GetPlayer(*bot, member.Guid) : nullptr; tank && bot->IsWithinDistInMap(tank, info->GetMaxRange(true, bot))
                    && bot->IsWithinLOSInMap(tank))
                {
                    SpellCastResult const result = bot->CastSpell(tank, spell);
                    BotEvent("Combat", "target", "threat_handed").Bot(bot).UInt("spell", spell).Str("target", tank->GetName()).UInt("result", uint32(result)).Emit();
                    return;
                }
        }
    }

    /// Judges a cast on every creature it reaches, the first of them its target, and notes what is kept back. On one whose blow kills the member the cast
    /// counts as the \a most it does. The member's swings go on beside it.
    bool Allowed(Reader& reader, Player* bot, std::vector<Creature*> const& creatures, std::vector<float> const& adds, std::vector<float> const& most, float landSec, uint32 spell, char const* kind, bool log)
    {
        uint32 turned = 0;
        float blows = 0.0f;
        bool priority = false;
        Foe* first = nullptr;
        Creature* firstCreature = nullptr;
        Strike firstStrike;
        float firstMost = 0.0f;
        std::vector<std::pair<Foe*, float>> kept;
        std::vector<Foe> joined;
        joined.reserve(creatures.size());
        for (std::size_t i = 0; i < creatures.size(); ++i)
        {
            Foe* foe = reader.Shown->FindFoe(creatures[i]->GetGUID());
            // One that joined since the picture was built: the tank has nothing on it yet.
            if (!foe)
            {
                Player const* const victim = creatures[i]->GetVictim() ? creatures[i]->GetVictim()->ToPlayer() : nullptr;
                Member const* const on = victim ? reader.Shown->FindMember(victim->GetGUID()) : nullptr;
                if (!on || !on->Tank || creatures[i]->IsSessile() || !creatures[i]->CanHaveThreatList())
                    continue;
                joined.push_back({ .Guid = creatures[i]->GetGUID(), .Victim = victim->GetGUID(), .Entry = creatures[i]->GetEntry(), .Health = float(creatures[i]->GetHealth()), .OnTank = true });
                foe = &joined.back();
            }
            float const swings = spell ? SwingsBeside(*reader.Me, bot, creatures[i], landSec) : 0.0f;
            float const atMost = std::max(adds[i], most[i]) + swings;
            Strike strike = StrikeOf(*reader.Shown, *foe, *reader.Me, bot, creatures[i], atMost, landSec);
            Verdict const mostly = Judge(*foe, strike);
            strike.Adds = adds[i] + swings;
            Verdict const verdict = Judge(*foe, strike);
            // One that kills the member is not taken over from another member either: it is the tank's to take.
            bool const takes = verdict == Verdict::Relieves && strike.Adds >= Room(*foe, strike) && strike.LeftMs < TANK_IDLE_MS;
            if (mostly != Verdict::Turns && verdict != Verdict::Turns && !takes)
                continue;
            float const blow = BlowShare(bot, creatures[i]);
            if (blow < DEADLY_SHARE && verdict != Verdict::Turns)
                continue;
            ++turned;
            blows += blow;
            priority = foe->Priority;
            kept.emplace_back(foe, strike.Adds);
            if (!first)
            {
                first = foe;
                firstCreature = creatures[i];
                firstStrike = strike;
                firstMost = atMost;
            }
        }
        if (!first || Bears(blows, turned, priority) || TakenBack(blows, turned, creatures.size(), blows < DEADLY_SHARE && TauntStandsReady(bot, *reader.Shown, firstCreature)))
        {
            // The tank is asked for the one the member turns on itself.
            if (first && (priority || blows >= LIGHT_SHARE))
                KeepBack(*first, firstStrike.Adds);
            return true;
        }
        for (auto const& [foe, amount] : kept)
            KeepBack(*foe, amount);
        if (log)
        {
            WriteRefusal(*reader.Shown, *reader.Me, *first, bot, firstCreature, firstStrike, firstMost, spell, kind, turned, creatures.size(), blows);
            HandOver(bot, *reader.Shown);
        }
        return false;
    }
}

void BotThreatPictures::Build(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    for (ObjectGuid const party : controller.RunGroups())
    {
        BotInstanceController::Run& run = *controller.FindRun(party);
        Picture& picture = run.Threat;
        if (picture.BuiltMs && getMSTimeDiff(picture.BuiltMs, now) < BUILD_MS)
            continue;
        BotPerf::Scope const scope(BotPerf::Id::ThreatPicture);
        Player* const tank = run.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(map, run.Tank);
        Group const* const group = tank && tank->IsAlive() ? tank->GetGroup() : nullptr;
        if (!group)
        {
            picture = Picture();
            continue;
        }
        float const elapsed = picture.BuiltMs ? float(getMSTimeDiff(picture.BuiltMs, now)) / 1000.0f : 0.0f;
        std::vector<Player*> players;
        std::vector<Member> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
            {
                Member const* const before = picture.FindMember(member->GetGUID());
                Member kept = before ? *before : Member();
                kept.Guid = member->GetGUID();
                kept.Tank = member == tank || sBotLfgMgr->IsPartyTank(member);
                // What a member adds without a cast: a weapon blow at least, and what its swings have done.
                std::optional<CastModel> const swings = ModelOf(SpecOf(member), 0);
                float const power = PowerOf(member) * member->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_THREAT, SPELL_SCHOOL_MASK_NORMAL);
                kept.Light = power * std::max(0.5f, swings ? swings->Target.Next() : 0.0f);
                kept.LightMost = std::max(kept.Light, power * (swings ? swings->Target.Most() : 0.0f));
                members.push_back(kept);
                players.push_back(member);
            }

        std::vector<Creature*> creatures;
        for (Player* const member : players)
            for (auto const& entry : member->GetThreatManager().GetThreatenedByMeList())
                if (Creature* const creature = entry.second->GetOwner(); creature && creature->IsAlive() && std::ranges::find(creatures, creature) == creatures.end())
                    creatures.push_back(creature);

        std::vector<Foe> foes;
        std::vector<float> threats;
        foes.reserve(creatures.size());
        threats.reserve(creatures.size() * members.size());
        for (Creature* const creature : creatures)
        {
            ThreatManager& manager = creature->GetThreatManager();
            Foe const* const before = picture.FindFoe(creature->GetGUID());
            Foe foe = before ? *before : Foe();
            foe.Guid = creature->GetGUID();
            foe.Entry = creature->GetEntry();
            Unit const* const victim = creature->GetVictim();
            foe.Victim = victim ? victim->GetGUID() : ObjectGuid::Empty;
            foe.OnTank = foe.OnMember = foe.Strikes = false;
            foe.TankStruck = foe.TankStruck || std::ranges::contains(picture.Struck, foe.Guid);
            foe.VictimThreat = 0.0f;
            float tankThreat = 0.0f;
            bool reachesDealer = false;
            for (std::size_t m = 0; m < players.size(); ++m)
            {
                float const threat = manager.GetThreat(players[m]);
                threats.push_back(threat);
                if (members[m].Tank)
                    tankThreat = std::max(tankThreat, threat);
                else
                    reachesDealer = reachesDealer || creature->IsWithinMeleeRange(players[m]);
                if (players[m] == victim)
                {
                    foe.VictimThreat = threat;
                    foe.OnTank = members[m].Tank;
                    foe.OnMember = !members[m].Tank;
                    foe.Strikes = creature->IsWithinMeleeRange(players[m]);
                }
            }
            if (elapsed > 0.0f && before)
            {
                float const weight = std::min(1.0f, elapsed);
                foe.TankPerSec += (std::max(0.0f, tankThreat - before->TankThreat) / elapsed - foe.TankPerSec) * weight;
                foe.LossPerSec += (std::max(0.0f, before->Health - float(creature->GetHealth())) / elapsed - foe.LossPerSec) * weight;
            }
            if (tankThreat > foe.TankThreat)
                foe.TankGainMs = now ? now : 1;
            foe.TankThreat = tankThreat;
            foe.Health = float(creature->GetHealth());
            foe.HeldMs = BotRotationDetail::HelplessMs(creature);
            foe.TauntMs = 0;
            for (AuraEffect const* const taunt : creature->GetAuraEffectsByType(SPELL_AURA_MOD_TAUNT))
                if (auto const by = std::ranges::find(members, taunt->GetCasterGUID(), &Member::Guid); by != members.end() && by->Tank)
                    foe.TauntMs = std::max<uint32>(foe.TauntMs, uint32(std::max(0, taunt->GetBase()->GetDuration())));
            foe.Fixed = manager.GetFixateTarget() != nullptr;
            // Without a victim of the party's it goes for the highest threat, which is meant to be the tank's.
            if (!foe.OnTank && !foe.OnMember)
            {
                foe.VictimThreat = tankThreat;
                foe.OnTank = true;
            }
            bool const killFirst = BotInstanceController::IsKillFirst(creature->GetMapId(), foe.Entry);
            foe.Harmless = (!creature->CanMelee() && (creature->IsSessile() || killFirst)) || (!victim && (killFirst || tankThreat <= 0.0f))
                || (HoldsItsGround(creature) && !creature->isWorldBoss() && !BotDungeonDetail::IsEncounterBoss(creature) && !reachesDealer);
            foe.Priority = killFirst || BotInstanceController::FocusRank(creature->GetMapId(), foe.Entry) >= 0
                || BotEncounter::IsPriorityAddInCombat(creature);
            if (foe.WantedMs && getMSTimeDiff(foe.WantedMs, now) >= WANTED_MS)
            {
                foe.Wanted = 0.0f;
                foe.WantedMs = foe.LeftMs = 0;
            }

            // Every creature that leaves the tank for a member: whether the cast before it was seen to turn it.
            if (before && before->OnTank && foe.OnMember)
                if (auto const on = std::ranges::find(members, foe.Victim, &Member::Guid); on != members.end())
                {
                    bool const struck = on->StruckMs && int32(now - on->StruckMs) < 2000;
                    BotEvent("Combat", "target", "threat_turned").Bot(players[on - members.begin()]).Str("target", creature->GetName()).UInt("entry", foe.Entry)
                        .Str("target_guid", foe.Guid.ToString()).Real("mine", foe.VictimThreat).Real("tank", tankThreat).Real("tank_before", before->TankThreat)
                        .UInt("spell", struck ? on->StruckSpell : 0).Bool("on_struck", struck && on->Struck == foe.Guid).Real("foreseen", !struck ? 0.0f : on->Struck == foe.Guid ? on->StruckAdds : on->StruckBeside)
                        .Real("foreseen_most", struck && on->Struck == foe.Guid ? on->StruckMost : 0.0f).Real("swing", on->Light).Real("swing_most", on->LightMost)
                        .Bool("tank_struck", foe.TankStruck)
                        .Bool("priority", foe.Priority).UInt("held_ms", foe.HeldMs).Emit();
                }
            foes.push_back(foe);
        }
        picture.Members = std::move(members);
        picture.Foes = std::move(foes);
        picture.Threats = std::move(threats);
        picture.Struck.clear();
        picture.BuiltMs = now ? now : 1;

        // No refusal stops an effect that runs already: the tank is asked for what it will turn on its member.
        for (std::size_t m = 0; m < players.size(); ++m)
        {
            float const adds = picture.Members[m].Tank ? 0.0f : RunningAdds(players[m]);
            if (adds <= 0.0f)
                continue;
            for (std::size_t f = 0; f < creatures.size(); ++f)
            {
                Foe& foe = picture.Foes[f];
                Creature* const creature = creatures[f];
                Unit const* const fought = players[m]->GetVictim();
                if (!foe.OnTank || (players[m]->GetDistance(creature) > BESIDE_YD && (!fought || fought->GetDistance(creature) > BESIDE_YD)))
                    continue;
                if (Judge(foe, StrikeOf(picture, foe, picture.Members[m], players[m], creature, adds, 0.0f)) == Verdict::Turns)
                    KeepBack(foe, adds);
            }
        }
    }
}

void BotThreatPictures::BuildDamageNames()
{
    DamageNames();
}

std::vector<Creature*> BotThreatPictures::Arriving(Player* bot, float x, float y, float radius)
{
    std::vector<Creature*> arriving;
    Reader const reader(bot);
    if (!reader)
        return arriving;
    for (Foe const& foe : reader.Shown->Foes)
    {
        Creature* const creature = foe.OnTank ? ObjectAccessor::GetCreature(*bot, foe.Guid) : nullptr;
        Unit const* const tank = creature ? creature->GetVictim() : nullptr;
        if (tank && creature->isMoving() && tank->GetExactDist2d(x, y) <= radius && creature->GetExactDist2d(x, y) - creature->GetCombatReach() > radius)
            arriving.push_back(creature);
    }
    return arriving;
}

bool BotThreatPictures::Runs(Player const* bot)
{
    return RunningAdds(bot) > 0.0f;
}

bool BotThreatPictures::Covers(Player* bot)
{
    if (!bot->GetMap()->IsDungeon())
        return false;
    Reader const reader(bot);
    return reader && !reader.Me->Tank;
}

bool BotThreatPictures::CastAllowed(Player* bot, Unit* target, SpellInfo const* info)
{
    Creature* const creature = target ? target->ToCreature() : nullptr;
    if (!creature || !bot->GetMap()->IsDungeon() || info->HasAttribute(SPELL_ATTR1_NO_THREAT))
        return true;
    Reader reader(bot);
    if (!reader || reader.Me->Tank)
        return true;
    std::vector<Creature*> creatures = { creature };
    std::optional<CastModel> const model = ModelOf(SpecOf(bot), info->Id);
    bool const beside = model ? model->Beside.Next() > 0.0f : ReachesOthers(info);
    float const besideYd = model ? std::clamp(model->ReachYd.Next(), BESIDE_YD, BESIDE_MAX_YD) : BESIDE_YD;
    // What nobody has pulled is in no picture: a patrol that comes by is struck by the procs as well.
    if (beside && BotWakeGate::PatrolComesBy(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
            BESIDE_YD + BotAreaReach::INSTANT_MARGIN_YD, LandSec(bot, target, info) + BotAreaReach::PROC_LOOK_SEC))
        return false;
    std::vector<float> adds = { Adds(bot, target, info, false) };
    std::vector<float> most = { Adds(bot, target, info, false, true) };
    // One that runs in is there when the cast lands.
    float const landSec = LandSec(bot, target, info);
    if (beside)
        for (Foe const& foe : reader.Shown->Foes)
            if (Creature* const other = foe.Guid != creature->GetGUID() ? ObjectAccessor::GetCreature(*bot, foe.Guid) : nullptr;
                other && other->GetExactDist2d(creature) - other->GetCombatReach() <= besideYd + (other->isMoving() ? other->GetSpeed(MOVE_RUN) * landSec : 0.0f))
            {
                creatures.push_back(other);
                adds.push_back(Adds(bot, other, info, true));
                most.push_back(Adds(bot, other, info, true, true));
            }
    return Allowed(reader, bot, creatures, adds, most, landSec, info->Id, "cast", true);
}

bool BotThreatPictures::AreaAllowed(Player* bot, std::vector<Creature*> const& creatures, uint32 spellId, char const* kind, bool log)
{
    if (creatures.empty())
        return true;
    Reader reader(bot);
    if (!reader || reader.Me->Tank)
        return true;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID());
    // An area round the caster (Bladestorm) strikes every creature alike: what it did to the one the bot faced it does to each.
    bool const round = info && !info->NeedsExplicitUnitTarget();
    std::vector<float> adds, most;
    adds.reserve(creatures.size());
    most.reserve(creatures.size());
    for (Creature* const creature : creatures)
    {
        adds.push_back(std::max(Adds(bot, creature, info, true), round ? Adds(bot, creature, info, false) : 0.0f));
        most.push_back(std::max(Adds(bot, creature, info, true, true), round ? Adds(bot, creature, info, false, true) : 0.0f));
    }
    return Allowed(reader, bot, creatures, adds, most, info ? float(info->CalcCastTime()) / 1000.0f : 0.0f, spellId, kind, log);
}

bool BotThreatPictures::Holds(Player* bot, Unit* target, bool held)
{
    Creature* const creature = target ? target->ToCreature() : nullptr;
    if (!creature)
        return false;
    Reader reader(bot);
    if (!reader || reader.Me->Tank)
        return false;
    std::vector<float> const adds = { reader.Me->Light * (held ? 2.0f : 1.0f) };
    std::vector<float> const most = { std::max(adds.front(), reader.Me->LightMost) };
    return !Allowed(reader, bot, { creature }, adds, most, 0.0f, 0, "target", !held);
}

Unit* BotThreatPictures::Instead(Player* bot, Unit* except)
{
    /// How far a melee member goes for it.
    constexpr float MELEE_WALK_YD = 8.0f;
    constexpr float RANGED_YD = 35.0f;
    Reader reader(bot);
    if (!reader)
        return nullptr;
    bool const ranged = BotAI::ResolveCombatPosture(bot) != BotAI::CombatPosture::Melee;
    Creature* best = nullptr;
    float bestRoom = 0.0f;
    for (Foe const& foe : reader.Shown->Foes)
    {
        Creature* const creature = except && foe.Guid == except->GetGUID() ? nullptr : ObjectAccessor::GetCreature(*bot, foe.Guid);
        if (!creature || bot->GetDistance(creature) > (ranged ? RANGED_YD : MELEE_WALK_YD) || !bot->IsValidAttackTarget(creature)
            || creature->HasBreakableByDamageCrowdControlAura())
            continue;
        Strike const strike = StrikeOf(*reader.Shown, foe, *reader.Me, bot, creature, reader.Me->Light * 2.0f, 0.0f);
        float const room = Room(foe, strike);
        if (Judge(foe, strike) == Verdict::Turns || (best && room <= bestRoom) || !bot->IsWithinLOSInMap(creature))
            continue;
        best = creature;
        bestRoom = room;
    }
    return best;
}

float BotThreatPictures::HealTurns(Player* healer, float amount, uint32& creatures)
{
    /// Half a heal is threat, shared by all that fight the healed one (`ThreatManager::ForwardThreatForAssistingMe`).
    constexpr float HEAL_THREAT = 0.5f;
    Reader reader(healer);
    if (!reader || reader.Shown->Foes.empty())
        return 0.0f;
    float const adds = amount * HEAL_THREAT / float(reader.Shown->Foes.size());
    float blows = 0.0f;
    for (Foe& foe : reader.Shown->Foes)
        if (Creature* const creature = foe.OnTank ? ObjectAccessor::GetCreature(*healer, foe.Guid) : nullptr;
            creature && Judge(foe, StrikeOf(*reader.Shown, foe, *reader.Me, healer, creature, adds, 0.0f)) == Verdict::Turns)
        {
            blows += BlowShare(healer, creature);
            KeepBack(foe, adds);
            ++creatures;
        }
    return blows;
}

Claim BotThreatPictures::ClaimOf(Player* tank, Unit* unit)
{
    Claim claim{ .TankYd = tank->GetExactDist2d(unit) };
    if (Reader const reader(tank); reader)
        if (Foe const* const foe = reader.Shown->FindFoe(unit->GetGUID()))
        {
            claim.Wanted = foe->Wanted;
            claim.Priority = foe->Priority && foe->Wanted > 0.0f;
        }
    return claim;
}

bool BotThreatPictures::TankStruck(Player* tank, Unit const* unit)
{
    Reader const reader(tank);
    if (!reader)
        return unit->GetThreatManager().GetThreat(tank, true) > 0.0f;
    Foe const* const foe = reader.Shown->FindFoe(unit->GetGUID());
    return (foe && foe->TankStruck) || std::ranges::contains(reader.Shown->Struck, unit->GetGUID());
}

/// Notes a cast that has begun for the picture: what was chosen instead of a refused one, and what it is expected to do.
static void NoteBegun(Player* bot, Unit* target, SpellInfo const* info, uint32 landMs)
{
    uint32 const now = getMSTime();
    Reader reader(bot);
    if (!reader)
        return;
    Member& me = *reader.Me;
    if (me.RefusedMs && getMSTimeDiff(me.RefusedMs, now) < ROW_MS)
        BotEvent("Combat", "target", "threat_instead").Bot(bot).UInt("refused", me.RefusedSpell).Str("refused_guid", me.Refused.ToString()).UInt("spell", info->Id)
            .Str("target", target->GetName()).Str("target_guid", target->GetGUID().ToString()).Bool("same_target", me.Refused == target->GetGUID())
            .UInt("after_ms", getMSTimeDiff(me.RefusedMs, now)).Emit();
    me.RefusedMs = 0;
    me.Struck = target->GetGUID();
    me.StruckSpell = info->Id;
    me.StruckMs = landMs ? landMs : 1;
    me.StruckAdds = Adds(bot, target, info, target == bot);
    me.StruckMost = Adds(bot, target, info, target == bot, true);
    me.StruckBeside = Adds(bot, target, info, true);
}

void BotThreatPictures::NoteCast(Player* bot, Unit* target, SpellInfo const* info, bool begun)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || !target || !bot->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(bot) || (target != bot && !bot->IsValidAttackTarget(target)))
        return;
    uint32 const now = getMSTime();
    auto& casts = ai->ThreatCasts();
    // Begun: the time its own cast takes, haste and a proc that makes it instant counted, moves its landing.
    if (begun)
    {
        Spell const* const spell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        float const flight = target == bot || info->Speed <= 0.0f ? 0.0f : bot->GetDistance(target) / info->Speed;
        if (casts[1].Spell == info->Id)
            casts[1].LandMs = now + (spell && spell->m_spellInfo->Id == info->Id ? uint32(std::max(0, spell->GetCastTime())) : 0) + uint32(flight * 1000.0f);
        NoteBegun(bot, target, info, casts[1].LandMs);
        return;
    }
    Learn(casts[0]);
    casts[0] = casts[1];
    casts[1] = BotThreatCast{ .Spec = SpecOf(bot), .Spell = info->Id, .Target = target->GetGUID(), .LandMs = now, .Power = PowerOf(bot) };
}

void BotThreatPictures::NoteHit(Player* bot, Unit const* victim, float amount, bool swing)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai)
        return;
    uint32 const now = getMSTime();
    if (sBotLfgMgr->IsPartyTank(bot))
        if (Reader const reader(bot); reader && !std::ranges::contains(reader.Shown->Struck, victim->GetGUID()))
            reader.Shown->Struck.push_back(victim->GetGUID());
    // The later cast that has landed by now is the hit's.
    auto& casts = ai->ThreatCasts();
    BotThreatCast* of = nullptr;
    for (BotThreatCast& cast : casts)
        if (cast.Spell && int32(now - cast.LandMs) >= -150 && int32(now - cast.LandMs) <= int32(CAST_HITS_MS))
            of = &cast;
    // A swing that falls beside a cast is not learned: its procs cannot be told from the cast's hits. Those that fall alone show what a swing does.
    BotThreatRunning& running = ai->ThreatRunning();
    bool const same = running.Swing > 0.0f && getMSTimeDiff(running.SwingMs, now) <= SWING_HITS_MS;
    if (swing && !same)
    {
        LearnSwing(bot, running);
        if (!of)
        {
            running.SwingAt = victim->GetGUID();
            running.SwingMs = now;
            running.Swing = amount;
        }
    }
    else if (same && !of && running.SwingAt == victim->GetGUID())
        running.Swing += amount;
    // A swing is judged by itself and counted beside the casts (`SwingsBeside`).
    if (swing)
        return;
    if (of)
    {
        BotThreatCast& cast = *of;
        if (victim->GetGUID() == cast.Target)
            cast.OnTarget += amount;
        else
        {
            if (cast.BesideGuid != victim->GetGUID())
            {
                cast.BesideGuid = victim->GetGUID();
                cast.BesideNow = 0.0f;
            }
            cast.BesideNow += amount;
            if (Unit const* const aimed = ObjectAccessor::GetUnit(*bot, cast.Target))
                cast.BesideYd = std::max(cast.BesideYd, std::max(0.0f, victim->GetExactDist2d(aimed) - victim->GetCombatReach()));
            cast.Beside = std::max(cast.Beside, cast.BesideNow);
        }
        return;
    }
    running.Most = running.AtMs && getMSTimeDiff(running.AtMs, now) < RUNNING_MS ? std::max(running.Most, amount) : amount;
    running.AtMs = now ? now : 1;
}
