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

#include "BotPullPlan.h"
#include "BotSoakPlanner.h"
#include "StringFormat.h"
#include <algorithm>
#include <cstdlib>
#include <map>

namespace BotPullPlan
{
    namespace
    {
        /// An external window lasts from the cast's start to this long after its end.
        constexpr uint32 ExternalAfterCastMs = 6000;
        /// The longest a plan reaches (a phase that never ends in the projection stops here).
        constexpr uint32 MaxPlanMs = 20 * 60 * 1000;

        bool IsExcluded(Input const& in, ObjectGuid bot, EntryKind kind, uint32 atMs)
        {
            return std::any_of(in.Excluded.begin(), in.Excluded.end(), [&](Input::Exclusion const& e)
            {
                return e.Bot == bot && e.Kind == kind && atMs < e.UntilMs;
            });
        }

        /// The member whose ability is ready at \a atMs with the fewest entries of \a kind so far (then the input's order), and
        /// that ability; null when none is. \a healers: healers only (the group cooldown sequence plan orders healers).
        MemberDef const* PickReady(Input const& in, EntryKind kind, uint32 atMs, std::vector<Ability> MemberDef::* list,
            std::map<std::pair<ObjectGuid, uint32>, uint32>& nextFree, std::map<ObjectGuid, uint32>& assigned, Ability const*& picked,
            bool healers = false)
        {
            MemberDef const* best = nullptr;
            picked = nullptr;
            for (MemberDef const& member : in.Members)
            {
                if (!member.Alive || IsExcluded(in, member.Guid, kind, atMs) || (healers && member.RoleOf != Role::Healer))
                    continue;
                for (Ability const& ability : member.*list)
                {
                    auto const free = nextFree.find({ member.Guid, ability.Spell });
                    uint32 const readyAt = free != nextFree.end() ? free->second : in.NowMs + ability.ReadyInMs;
                    if (readyAt > atMs)
                        continue;
                    if (!best || assigned[member.Guid] < assigned[best->Guid])
                    {
                        best = &member;
                        picked = &ability;
                    }
                    break;
                }
            }
            if (best && picked)
            {
                nextFree[{ best->Guid, picked->Spell }] = atMs + picked->RecoveryMs;
                ++assigned[best->Guid];
            }
            return best;
        }

        EntryKind EntryKindOf(BotOrder::OrderKind kind, bool& known)
        {
            known = true;
            switch (kind)
            {
                case BotOrder::OrderKind::Kick: return EntryKind::Kick;
                case BotOrder::OrderKind::GroupCooldown: return EntryKind::GroupCooldown;
                case BotOrder::OrderKind::External: return EntryKind::External;
                case BotOrder::OrderKind::Soak: return EntryKind::Soak;
                case BotOrder::OrderKind::WalkOut: return EntryKind::WalkOut;
                case BotOrder::OrderKind::Stand: return EntryKind::Stand;
                case BotOrder::OrderKind::Spread: return EntryKind::Spread;
                case BotOrder::OrderKind::Stack: return EntryKind::Stack;
                case BotOrder::OrderKind::Target: return EntryKind::Target;
                case BotOrder::OrderKind::Lust: return EntryKind::Lust;
                default: known = false; return EntryKind::Cast;
            }
        }

        bool SameRole(Role role, BotOrder::PositionRole position)
        {
            switch (position)
            {
                case BotOrder::PositionRole::Tank: return role == Role::Tank;
                // A tank that does not hold the boss stands on the melee rim, and so does a healer whose combat posture
                // turns to melee (a Holy Paladin), before the pull or during it.
                case BotOrder::PositionRole::Melee: return role == Role::Melee || role == Role::Tank || role == Role::Healer;
                case BotOrder::PositionRole::Ranged: return role == Role::Ranged;
                case BotOrder::PositionRole::Healer: return role == Role::Healer;
                // A stand pair's spot is every member's stand of the phase, whatever its role.
                case BotOrder::PositionRole::Pair: return true;
                default: return false;
            }
        }

        std::string Escape(std::string const& text)
        {
            std::string out;
            for (char c : text)
            {
                if (c == '"' || c == '\\')
                    out += '\\';
                if (static_cast<unsigned char>(c) >= 0x20)
                    out += c;
            }
            return out;
        }
    }

    char const* EntryKindName(EntryKind kind)
    {
        switch (kind)
        {
            case EntryKind::Cast: return "cast";
            case EntryKind::Kick: return "kick";
            case EntryKind::GroupCooldown: return "group_cooldown";
            case EntryKind::External: return "external";
            case EntryKind::Lust: return "lust";
            case EntryKind::Soak: return "soak";
            case EntryKind::WalkOut: return "walk_out";
            case EntryKind::Stand: return "stand";
            case EntryKind::Spread: return "spread";
            case EntryKind::Stack: return "stack";
            case EntryKind::Target: return "target";
        }
        return "?";
    }

    char const* RoleName(Role role)
    {
        switch (role)
        {
            case Role::Tank: return "tank";
            case Role::Healer: return "healer";
            case Role::Melee: return "melee";
            case Role::Ranged: return "ranged";
        }
        return "?";
    }

    bool CountedKind(BotOrder::OrderKind kind)
    {
        switch (kind)
        {
            case BotOrder::OrderKind::Kick:
            case BotOrder::OrderKind::GroupCooldown:
            case BotOrder::OrderKind::External:
            case BotOrder::OrderKind::Soak:
            case BotOrder::OrderKind::WalkOut:
            case BotOrder::OrderKind::Stand:
            case BotOrder::OrderKind::Spread:
            case BotOrder::OrderKind::Stack:
            case BotOrder::OrderKind::Lust:
                return true;
            default:
                return false;
        }
    }

    std::vector<uint32> Expand(uint32 firstMs, std::vector<uint32> const& repeats, uint32 lengthMs)
    {
        std::vector<uint32> out;
        uint32 at = firstMs;
        std::size_t next = 0;
        while (at <= lengthMs && at <= MaxPlanMs)
        {
            out.push_back(at);
            if (repeats.empty())
                break;
            uint32 const step = repeats[next % repeats.size()];
            if (!step)
                break;
            at += step;
            ++next;
        }
        return out;
    }

    MemberDef const* PickLust(Input const& in, uint32 atMs)
    {
        auto const rank = [](Role role)
        {
            switch (role)
            {
                case Role::Healer: return 0;
                case Role::Ranged: return 1;
                case Role::Melee: return 2;
                case Role::Tank: return 3;
            }
            return 3;
        };
        MemberDef const* best = nullptr;
        for (MemberDef const& member : in.Members)
        {
            if (!member.Alive || !member.Lust || member.Sated || IsExcluded(in, member.Guid, EntryKind::Lust, in.NowMs))
                continue;
            if (member.LustReadyInMs > (atMs > in.NowMs ? atMs - in.NowMs : 0))
                continue;
            if (!best || rank(member.RoleOf) < rank(best->RoleOf))
                best = &member;
        }
        return best;
    }

    Plan Build(Input const& in, Plan const* previous)
    {
        Plan plan;
        plan.Party = in.Party;
        plan.Encounter = in.Encounter;
        plan.Boss = in.Boss;
        plan.Version = in.Version;
        plan.Reason = in.Reason;
        plan.BuiltAtMs = in.NowMs;
        plan.Phase = in.Phase;
        plan.Phases = in.Phases;

        // A re-plan keeps what already happened: the timed entries that began before now, and the phase-wide entries of
        // the phases already over.
        bool lustKept = false;
        if (previous)
        {
            plan.NextId = previous->NextId;
            plan.Shifts = previous->Shifts;
            for (Entry const& entry : previous->Entries)
            {
                bool const phaseWide = entry.Kind == EntryKind::Stand || entry.Kind == EntryKind::Target;
                bool const keep = phaseWide ? entry.Phase < in.Phase : entry.AtMs < in.NowMs;
                if (!keep)
                    continue;
                Entry kept = entry;
                if (kept.State == Status::Planned)
                    kept.State = Status::Past;
                // A lust entry whose member died or refused before the cast is planned again for another member.
                bool const lustLost = kept.Kind == EntryKind::Lust && kept.ActualMs < 0 && !in.LustSpent
                    && (IsExcluded(in, kept.Bot, EntryKind::Lust, in.NowMs)
                        || std::none_of(in.Members.begin(), in.Members.end(), [&](MemberDef const& m) { return m.Guid == kept.Bot && m.Alive; }));
                lustKept = lustKept || (kept.Kind == EntryKind::Lust && !lustLost);
                plan.Entries.push_back(std::move(kept));
            }
        }

        auto add = [&plan](Entry entry) -> Entry&
        {
            entry.Id = plan.NextId++;
            plan.Entries.push_back(std::move(entry));
            return plan.Entries.back();
        };

        std::map<uint8, PhaseDef const*> phases;
        for (PhaseDef const& phase : in.Phases)
            phases[phase.Id] = &phase;

        // The casts in time order.
        struct Timed { CastDef const* Cast; uint32 AtMs; };
        std::vector<Timed> timed;
        for (CastDef const& cast : in.Casts)
        {
            auto const phase = phases.find(cast.Phase);
            if (phase == phases.end() || cast.Phase < in.Phase)
                continue;
            int64 at = int64(phase->second->StartMs) + cast.PhaseMs;
            if (auto const shift = plan.Shifts.find({ cast.Phase, cast.CasterEntry, cast.Spell }); shift != plan.Shifts.end())
                at += shift->second;
            // A cast already begun still plans the windows it opens later (a raid cooldown window after it).
            if (at + std::max<int64>(cast.WindowToMs, cast.CastMs) < int64(in.NowMs) || at < 0)
                continue;
            timed.push_back({ &cast, uint32(at) });
        }
        std::stable_sort(timed.begin(), timed.end(), [](Timed const& a, Timed const& b) { return a.AtMs < b.AtMs; });

        std::map<std::pair<ObjectGuid, uint32>, uint32> kickFree, cooldownFree, externalFree;
        std::map<ObjectGuid, uint32> cooldownCount, externalCount;
        std::map<uint32, uint8> kickOrdinal;     // per caster entry
        std::vector<MemberDef const*> kickers;
        for (MemberDef const& member : in.Members)
            if (member.Alive && member.KickRank != 0xFF && member.Kick.Spell)
                kickers.push_back(&member);
        std::stable_sort(kickers.begin(), kickers.end(), [](MemberDef const* a, MemberDef const* b) { return a->KickRank < b->KickRank; });
        std::size_t kickTurn = 0;

        for (Timed const& t : timed)
        {
            CastDef const& cast = *t.Cast;
            uint32 const phaseStart = phases[cast.Phase]->StartMs;
            Entry base;
            base.Phase = cast.Phase;
            base.Spell = cast.Spell;
            base.CasterEntry = cast.CasterEntry;
            base.AtMs = t.AtMs;
            base.EndMs = t.AtMs + cast.CastMs;
            base.PhaseMs = t.AtMs - std::min(t.AtMs, phaseStart);
            base.ShiftMs = int32(int64(t.AtMs) - int64(phaseStart) - int64(cast.PhaseMs));

            // A cast begun before the re-plan: its entries were kept from the previous plan, only a later window is new.
            bool const past = t.AtMs < in.NowMs;
            if (past)
            {
                if (cast.Interruptible)
                    ++kickOrdinal[cast.CasterEntry];
                if (cast.RaidCooldown && t.AtMs + cast.WindowFromMs >= in.NowMs)
                {
                    Entry window = base;
                    window.Kind = EntryKind::GroupCooldown;
                    window.AtMs = t.AtMs + cast.WindowFromMs;
                    window.EndMs = t.AtMs + cast.WindowToMs;
                    window.PhaseMs = window.AtMs - std::min(window.AtMs, phaseStart);
                    Ability const* ability = nullptr;
                    if (MemberDef const* const healer = PickReady(in, EntryKind::GroupCooldown, window.AtMs, &MemberDef::RaidCooldowns,
                        cooldownFree, cooldownCount, ability, true))
                    {
                        window.Bot = healer->Guid;
                        window.BotName = healer->Name;
                        window.BotSpell = ability->Spell;
                    }
                    add(window);
                }
                continue;
            }

            Entry castEntry = base;
            castEntry.Kind = EntryKind::Cast;
            add(castEntry);

            if (cast.Interruptible)
            {
                Entry kick = base;
                kick.Kind = EntryKind::Kick;
                kick.Slot = ++kickOrdinal[cast.CasterEntry];
                // The ranked kickers in turn, from where the last kick left off, each only once its interrupt is back.
                for (std::size_t i = 0; i < kickers.size(); ++i)
                {
                    MemberDef const* const member = kickers[(kickTurn + i) % kickers.size()];
                    if (IsExcluded(in, member->Guid, EntryKind::Kick, t.AtMs))
                        continue;
                    auto const free = kickFree.find({ member->Guid, member->Kick.Spell });
                    uint32 const readyAt = free != kickFree.end() ? free->second : in.NowMs + member->Kick.ReadyInMs;
                    if (readyAt > t.AtMs)
                        continue;
                    kick.Bot = member->Guid;
                    kick.BotName = member->Name;
                    kick.BotSpell = member->Kick.Spell;
                    kickFree[{ member->Guid, member->Kick.Spell }] = t.AtMs + member->Kick.RecoveryMs;
                    kickTurn = (kickTurn + i + 1) % kickers.size();
                    break;
                }
                kick.Of = uint8(std::min<std::size_t>(kickers.size(), 255));
                add(kick);
            }
            if (cast.RaidCooldown)
            {
                Entry window = base;
                window.Kind = EntryKind::GroupCooldown;
                window.AtMs = t.AtMs + cast.WindowFromMs;
                window.EndMs = t.AtMs + cast.WindowToMs;
                window.PhaseMs = window.AtMs - phaseStart;
                Ability const* ability = nullptr;
                if (MemberDef const* const healer = PickReady(in, EntryKind::GroupCooldown, window.AtMs, &MemberDef::RaidCooldowns,
                    cooldownFree, cooldownCount, ability, true))
                {
                    window.Bot = healer->Guid;
                    window.BotName = healer->Name;
                    window.BotSpell = ability->Spell;
                }
                add(window);
            }
            if (cast.Damaging || cast.RaidCooldown)
            {
                Entry window = base;
                window.Kind = EntryKind::External;
                window.EndMs = t.AtMs + std::max(cast.CastMs, cast.WindowToMs) + ExternalAfterCastMs;
                Ability const* ability = nullptr;
                if (MemberDef const* const healer = PickReady(in, EntryKind::External, window.AtMs, &MemberDef::Externals,
                    externalFree, externalCount, ability))
                {
                    window.Bot = healer->Guid;
                    window.BotName = healer->Name;
                    window.BotSpell = ability->Spell;
                }
                add(window);
            }
            if (cast.Soak)
            {
                Entry soak = base;
                soak.Kind = EntryKind::Soak;
                soak.Count = cast.Soakers;
                add(soak);
            }
            if (cast.WalkOut)
            {
                Entry walk = base;
                walk.Kind = EntryKind::WalkOut;
                add(walk);
            }
            if (cast.SpreadAura || cast.StackAura)
            {
                Entry area = base;
                area.Kind = cast.SpreadAura ? EntryKind::Spread : EntryKind::Stack;
                add(area);
            }
        }

        // Per phase from the current one: each living member's stand, and the target order.
        for (PhaseDef const& phase : in.Phases)
        {
            if (phase.Id < in.Phase)
                continue;
            uint32 const end = phase.StartMs + phase.LengthMs;
            for (Role role : { Role::Tank, Role::Melee, Role::Ranged, Role::Healer })
            {
                std::vector<MemberDef const*> of;
                for (MemberDef const& member : in.Members)
                    if (member.Alive && member.RoleOf == role)
                        of.push_back(&member);
                std::stable_sort(of.begin(), of.end(), [](MemberDef const* a, MemberDef const* b) { return a->Name < b->Name; });
                for (std::size_t i = 0; i < of.size(); ++i)
                {
                    Entry stand;
                    stand.Kind = EntryKind::Stand;
                    stand.Phase = phase.Id;
                    stand.AtMs = std::max(phase.StartMs, in.NowMs);
                    stand.EndMs = std::max(end, stand.AtMs);
                    stand.PhaseMs = stand.AtMs - phase.StartMs;
                    stand.Bot = of[i]->Guid;
                    stand.BotName = of[i]->Name;
                    stand.StandRole = role;
                    stand.Slot = uint8(i);
                    stand.Of = uint8(std::min<std::size_t>(of.size(), 255));
                    add(stand);
                }
            }
            for (std::size_t rank = 0; rank < phase.TargetOrder.size(); ++rank)
            {
                Entry target;
                target.Kind = EntryKind::Target;
                target.Phase = phase.Id;
                target.AtMs = std::max(phase.StartMs, in.NowMs);
                target.EndMs = std::max(end, target.AtMs);
                target.PhaseMs = target.AtMs - phase.StartMs;
                target.TargetEntry = phase.TargetOrder[rank];
                target.Slot = uint8(rank + 1);
                target.Of = uint8(std::min<std::size_t>(phase.TargetOrder.size(), 255));
                add(target);
            }
        }

        // Bloodlust at its moment from the pull (now, when a re-plan comes later), by the member `PickLust` chooses.
        if (!lustKept && !in.LustSpent)
        {
            uint32 const atMs = std::max(in.LustAtMs, in.NowMs);
            if (atMs <= in.LustAtMs + LustWindowMs)
                if (MemberDef const* const member = PickLust(in, atMs))
                {
                    Entry lust;
                    lust.Kind = EntryKind::Lust;
                    lust.Phase = in.Phase ? in.Phase : (in.Phases.empty() ? 0 : in.Phases.front().Id);
                    lust.AtMs = atMs;
                    lust.EndMs = in.LustAtMs + LustWindowMs;
                    if (PhaseDef const* const phase = phases.count(lust.Phase) ? phases[lust.Phase] : nullptr)
                        lust.PhaseMs = atMs > phase->StartMs ? atMs - phase->StartMs : 0;
                    lust.Bot = member->Guid;
                    lust.BotName = member->Name;
                    lust.BotSpell = member->Lust;
                    add(lust);
                }
        }

        // A soak's or walk-out's members assigned before the re-plan stay assigned, the dead left out.
        if (previous)
        {
            auto const alive = [&in](ObjectGuid guid)
            {
                return std::any_of(in.Members.begin(), in.Members.end(), [&](MemberDef const& m) { return m.Guid == guid && m.Alive; });
            };
            for (Entry& entry : plan.Entries)
            {
                if ((entry.Kind != EntryKind::Soak && entry.Kind != EntryKind::WalkOut) || entry.AtMs < in.NowMs)
                    continue;
                for (Entry const& old : previous->Entries)
                {
                    if (old.Kind != entry.Kind || old.Spell != entry.Spell || old.CasterEntry != entry.CasterEntry || old.Phase != entry.Phase
                        || std::abs(int64(old.AtMs) - int64(entry.AtMs)) > int64(MatchSlackMs) || (old.Bot.IsEmpty() && old.Bots.empty()))
                        continue;
                    if (!old.Bot.IsEmpty() && alive(old.Bot))
                    {
                        entry.Bot = old.Bot;
                        entry.BotName = old.BotName;
                    }
                    for (std::size_t i = 0; i < old.Bots.size(); ++i)
                        if (alive(old.Bots[i]))
                        {
                            entry.Bots.push_back(old.Bots[i]);
                            entry.BotNames.push_back(i < old.BotNames.size() ? old.BotNames[i] : std::string());
                        }
                    entry.Assigned = old.Assigned;
                    break;
                }
            }
        }

        std::stable_sort(plan.Entries.begin(), plan.Entries.end(), [](Entry const& a, Entry const& b)
        {
            return a.AtMs != b.AtMs ? a.AtMs < b.AtMs : a.Id < b.Id;
        });
        return plan;
    }

    bool Assigns(Entry const& entry, ObjectGuid bot)
    {
        if (bot.IsEmpty())
            return false;
        return entry.Bot == bot || std::find(entry.Bots.begin(), entry.Bots.end(), bot) != entry.Bots.end();
    }

    Entry const* Assignee(Plan const& plan, EntryKind kind, uint32 spell, uint32 casterEntry, uint32 atMs)
    {
        Entry const* best = nullptr;
        int64 bestDistance = 0;
        for (Entry const& entry : plan.Entries)
        {
            if (entry.Kind != kind || (entry.Bot.IsEmpty() && entry.Bots.empty()))
                continue;
            if (spell && entry.Spell && entry.Spell != spell)
                continue;
            if (casterEntry && entry.CasterEntry && entry.CasterEntry != casterEntry)
                continue;
            int64 const from = int64(entry.AtMs) - MatchSlackMs;
            int64 const to = int64(std::max(entry.EndMs, entry.AtMs)) + MatchSlackMs;
            if (int64(atMs) < from || int64(atMs) > to)
                continue;
            int64 distance = std::abs(int64(atMs) - int64(entry.AtMs));
            if (atMs >= entry.AtMs && atMs <= std::max(entry.EndMs, entry.AtMs))
                distance = 0;
            if (!best || distance < bestDistance)
            {
                best = &entry;
                bestDistance = distance;
            }
        }
        return best;
    }

    bool AssignSoak(Plan& plan, uint32 entryId, std::vector<SoakMember> const& members, SoakProjection const& projection, bool freeze)
    {
        auto const found = std::find_if(plan.Entries.begin(), plan.Entries.end(), [entryId](Entry const& e) { return e.Id == entryId; });
        if (found == plan.Entries.end() || found->Kind != EntryKind::Soak || found->Assigned)
            return false;
        Entry& entry = *found;

        // The soak planner's choice on the projection, as its first plan of the cast (an empty lane).
        BotOrder::Board board;
        BotSoakPlan::State state;
        BotSoakPlan::Lane const lane(board, state);
        BotSoakPlan::Config const config;
        BotSoakPlan::Snapshot snapshot;
        ObjectGuid const party = plan.Party;
        snapshot.Parties.push_back(party);
        for (SoakMember const& m : members)
        {
            BotSoakPlan::Member member;
            member.Guid = m.Guid;
            member.Name = m.Name;
            member.Party = party;
            member.Bot = m.Bot;
            member.Alive = m.Alive;
            member.Tank = m.Tank;
            member.Healer = m.Healer;
            member.X = m.X;
            member.Y = m.Y;
            member.RunSpeed = m.RunSpeed;
            snapshot.Members.push_back(member);
        }
        BotSoakPlan::Cast cast;
        cast.Party = party;
        cast.CasterEntry = entry.CasterEntry;
        cast.Spell = entry.Spell;
        cast.Marked = projection.Marked;
        cast.X = projection.X;
        cast.Y = projection.Y;
        cast.Radius = projection.Radius;
        cast.RuleSoakers = projection.RuleSoakers;
        cast.AtCaster = projection.AtCaster;
        cast.RemainingMs = int32(std::min<uint32>(projection.LandInMs, 0x7FFFFFFF));
        snapshot.Casts.push_back(cast);

        ObjectGuid marked;
        std::string markedName;
        std::vector<ObjectGuid> bots;
        std::vector<std::string> names;
        for (BotSoakPlan::Order const& order : BotSoakPlan::PlanSoaks(snapshot, lane, config))
        {
            if (order.Soak.Marked)
            {
                marked = order.Bot;
                markedName = order.BotName;
                continue;
            }
            bots.push_back(order.Bot);
            names.push_back(order.BotName);
        }
        if (marked.IsEmpty() && !projection.Marked.IsEmpty())
            for (SoakMember const& m : members)
                if (m.Guid == projection.Marked)
                {
                    marked = m.Guid;
                    markedName = m.Name;
                }
        bool const changed = marked != entry.Bot || bots != entry.Bots;
        entry.Bot = marked;
        entry.BotName = markedName;
        entry.Bots = std::move(bots);
        entry.BotNames = std::move(names);
        entry.Count = uint8(std::min<std::size_t>(entry.Bots.size() + (entry.Bot.IsEmpty() ? 0 : 1), 255));
        entry.Assigned = freeze;
        return changed;
    }

    bool AssignKick(Plan& plan, uint32 entryId, std::vector<KickCandidate> const& candidates, bool freeze)
    {
        auto const found = std::find_if(plan.Entries.begin(), plan.Entries.end(), [entryId](Entry const& e) { return e.Id == entryId; });
        if (found == plan.Entries.end() || found->Kind != EntryKind::Kick || found->Assigned)
            return false;
        Entry& entry = *found;
        uint32 const latest = std::max(entry.EndMs, entry.AtMs + KickLeftMs) - KickLeftMs;
        auto const fits = [&](KickCandidate const& c)
        {
            if (!c.InRange || c.ReadyAtMs > latest)
                return false;
            for (Entry const& other : plan.Entries)
                if (other.Kind == EntryKind::Kick && other.Id != entry.Id && other.Bot == c.Guid
                    && std::abs(int64(other.AtMs) - int64(entry.AtMs)) < int64(c.RecoveryMs))
                    return false;
            return true;
        };
        KickCandidate const* pick = nullptr;
        for (KickCandidate const& c : candidates)
            if (c.Guid == entry.Bot && fits(c))
                pick = &c;
        if (!pick)
            for (KickCandidate const& c : candidates)
                if (fits(c) && (!pick || c.Rank < pick->Rank || (c.Rank == pick->Rank && c.Name < pick->Name)))
                    pick = &c;
        entry.Assigned = freeze;
        if (!pick || pick->Guid == entry.Bot)
            return false;
        entry.Bot = pick->Guid;
        entry.BotName = pick->Name;
        entry.BotSpell = pick->Spell;
        return true;
    }

    uint32 AssignWalkOut(Plan& plan, uint32 spell, uint32 casterEntry, uint32 atMs, ObjectGuid bot, std::string const& name)
    {
        Entry* best = nullptr;
        int64 bestDistance = 0;
        for (Entry& entry : plan.Entries)
        {
            if (entry.Kind != EntryKind::WalkOut || entry.Spell != spell || entry.Assigned)
                continue;
            if (casterEntry && entry.CasterEntry && entry.CasterEntry != casterEntry)
                continue;
            int64 const distance = std::abs(int64(atMs) - int64(entry.AtMs));
            if (distance > int64(MatchSlackMs))
                continue;
            if (!best || distance < bestDistance)
            {
                best = &entry;
                bestDistance = distance;
            }
        }
        if (!best)
            return 0;
        best->Bot = bot;
        best->BotName = name;
        best->Assigned = true;
        return best->Id;
    }

    uint32 Match(Plan& plan, OrderRef const& order)
    {
        bool sameBot = false;
        return Match(plan, order, sameBot);
    }

    uint32 Match(Plan& plan, OrderRef const& order, bool& sameBotOut)
    {
        sameBotOut = false;
        bool known = false;
        EntryKind const kind = EntryKindOf(order.Kind, known);
        if (!known)
            return 0;

        Entry* best = nullptr;
        int64 bestDistance = 0;
        bool bestSameBot = false;
        for (Entry& entry : plan.Entries)
        {
            if (entry.Kind != kind)
                continue;
            bool sameBot = Assigns(entry, order.Bot);
            int64 distance = 0;
            switch (kind)
            {
                case EntryKind::Stand:
                    if (entry.Phase != order.Phase || !sameBot || !SameRole(entry.StandRole, order.Role))
                        continue;
                    break;
                case EntryKind::Target:
                    if (entry.Phase != order.Phase || entry.TargetEntry != order.TargetEntry)
                        continue;
                    break;
                default:
                {
                    // A kick, soak, walk-out or area order names its cast; a cooldown its driver (0: a group-deadly window, any
                    // window); an external no cast (any window).
                    if (kind != EntryKind::External && order.Spell && entry.Spell != order.Spell)
                        continue;
                    if (kind == EntryKind::Kick && order.TargetEntry && entry.CasterEntry && entry.CasterEntry != order.TargetEntry)
                        continue;
                    int64 const from = int64(entry.AtMs) - MatchSlackMs;
                    int64 const to = int64(std::max(entry.EndMs, entry.AtMs)) + MatchSlackMs;
                    if (int64(order.AtMs) < from || int64(order.AtMs) > to)
                        continue;
                    distance = std::abs(int64(order.AtMs) - int64(entry.AtMs));
                    if (int64(order.AtMs) >= int64(entry.AtMs) && order.AtMs <= std::max(entry.EndMs, entry.AtMs))
                        distance = 0;
                    break;
                }
            }
            if (!best || (sameBot && !bestSameBot) || (sameBot == bestSameBot && distance < bestDistance))
            {
                best = &entry;
                bestDistance = distance;
                bestSameBot = sameBot;
            }
        }
        if (!best)
            return 0;
        ++best->Orders;
        if (bestSameBot)
            ++best->SameBot;
        sameBotOut = bestSameBot;
        if (best->FirstOrderMs < 0)
            best->FirstOrderMs = order.AtMs;
        best->State = Status::Used;
        return best->Id;
    }

    uint32 NoteCast(Plan& plan, uint32 spell, uint32 casterEntry, uint32 atMs)
    {
        Entry* best = nullptr;
        int64 bestDistance = 0;
        Entry* late = nullptr;      // the earliest unseen entry more than the slack before the cast
        for (Entry& entry : plan.Entries)
        {
            if (entry.Kind != EntryKind::Cast || entry.Spell != spell || entry.ActualMs >= 0)
                continue;
            if (entry.CasterEntry && casterEntry && entry.CasterEntry != casterEntry)
                continue;
            int64 const distance = std::abs(int64(atMs) - int64(entry.AtMs));
            if (distance > MatchSlackMs)
            {
                if (entry.AtMs < atMs && distance <= int64(LateMatchMs) && (!late || entry.AtMs < late->AtMs))
                    late = &entry;
                continue;
            }
            if (!best || distance < bestDistance)
            {
                best = &entry;
                bestDistance = distance;
            }
        }
        if (!best)
            best = late;
        if (!best)
            return 0;
        best->ActualMs = atMs;
        best->State = Status::Used;
        uint32 const matched = best->Id;

        // The caster's later entries of this cast move with it, once its phase's start was seen (a phase's opening cast
        // moves nothing: its phase is re-planned from the start seen).
        int64 const delta = int64(atMs) - int64(best->AtMs);
        bool const phaseSeen = std::any_of(plan.Phases.begin(), plan.Phases.end(), [&](PhaseDef const& p) { return p.Id == best->Phase && p.Seen; });
        if (std::abs(delta) >= int64(ShiftMinMs) && phaseSeen && best->PhaseMs > 0)
        {
            uint32 const from = best->AtMs;
            uint8 const phase = best->Phase;
            uint32 const caster = best->CasterEntry;
            for (Entry& entry : plan.Entries)
            {
                if (entry.Id == matched || entry.Spell != spell || entry.Phase != phase || entry.CasterEntry != caster || entry.AtMs < from)
                    continue;
                if (entry.Kind == EntryKind::Cast && entry.ActualMs >= 0)
                    continue;
                if (entry.Kind == EntryKind::Stand || entry.Kind == EntryKind::Target)
                    continue;
                auto const move = [delta](uint32 value) { return uint32(std::max<int64>(0, int64(value) + delta)); };
                entry.AtMs = move(entry.AtMs);
                entry.EndMs = move(entry.EndMs);
                entry.PhaseMs = move(entry.PhaseMs);
                entry.ShiftMs += int32(delta);
            }
            plan.Shifts[{ phase, caster, spell }] = best->ShiftMs + int32(delta);
            std::stable_sort(plan.Entries.begin(), plan.Entries.end(), [](Entry const& a, Entry const& b)
            {
                return a.AtMs != b.AtMs ? a.AtMs < b.AtMs : a.Id < b.Id;
            });
        }
        return matched;
    }

    std::string EntriesJson(Plan const& plan)
    {
        std::string out = "[";
        bool first = true;
        for (Entry const& entry : plan.Entries)
        {
            if (!first)
                out += ',';
            first = false;
            out += Trinity::StringFormat("{{\"id\":{},\"kind\":\"{}\",\"phase\":{},\"at_ms\":{},\"end_ms\":{},\"phase_ms\":{}", entry.Id,
                EntryKindName(entry.Kind), entry.Phase, entry.AtMs, entry.EndMs, entry.PhaseMs);
            if (entry.Spell)
                out += Trinity::StringFormat(",\"spell\":{}", entry.Spell);
            if (entry.CasterEntry)
                out += Trinity::StringFormat(",\"caster\":{}", entry.CasterEntry);
            if (!entry.Bot.IsEmpty())
                out += Trinity::StringFormat(",\"bot\":\"{}\",\"bot_guid\":{}", Escape(entry.BotName), entry.Bot.GetCounter());
            if (!entry.Bots.empty())
            {
                out += ",\"bots\":[";
                for (std::size_t i = 0; i < entry.Bots.size(); ++i)
                    out += Trinity::StringFormat("{}\"{}\"", i ? "," : "", Escape(i < entry.BotNames.size() ? entry.BotNames[i] : std::string()));
                out += ']';
            }
            if (entry.Assigned)
                out += ",\"assigned\":true";
            if (entry.ShiftMs)
                out += Trinity::StringFormat(",\"shift_ms\":{}", entry.ShiftMs);
            if (entry.BotSpell)
                out += Trinity::StringFormat(",\"bot_spell\":{}", entry.BotSpell);
            if (entry.Kind == EntryKind::Stand)
                out += Trinity::StringFormat(",\"role\":\"{}\"", RoleName(entry.StandRole));
            if (entry.Kind == EntryKind::Stand || entry.Kind == EntryKind::Kick || entry.Kind == EntryKind::Target)
                out += Trinity::StringFormat(",\"slot\":{},\"of\":{}", entry.Slot, entry.Of);
            if (entry.TargetEntry)
                out += Trinity::StringFormat(",\"target_entry\":{}", entry.TargetEntry);
            if (entry.Count)
                out += Trinity::StringFormat(",\"count\":{}", entry.Count);
            if (entry.State != Status::Planned)
                out += Trinity::StringFormat(",\"state\":\"{}\"", entry.State == Status::Used ? "used" : "past");
            if (entry.ActualMs >= 0)
                out += Trinity::StringFormat(",\"actual_ms\":{}", entry.ActualMs);
            out += '}';
        }
        out += ']';
        return out;
    }

    std::string PhasesJson(Plan const& plan)
    {
        std::string out = "[";
        bool first = true;
        for (PhaseDef const& phase : plan.Phases)
        {
            if (!first)
                out += ',';
            first = false;
            out += Trinity::StringFormat("{{\"id\":{},\"name\":\"{}\",\"start_ms\":{},\"length_ms\":{},\"seen\":{},\"targets\":[",
                phase.Id, Escape(phase.Name), phase.StartMs, phase.LengthMs, phase.Seen ? "true" : "false");
            for (std::size_t i = 0; i < phase.TargetOrder.size(); ++i)
                out += Trinity::StringFormat("{}{}", i ? "," : "", phase.TargetOrder[i]);
            out += "]}";
        }
        out += ']';
        return out;
    }
}
