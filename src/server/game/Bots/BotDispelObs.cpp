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

#include "BotDispelObs.h"
#include "BotDispelPlanner.h"
#include "BotEventLog.h"
#include "BotRotationMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldSession.h"
#include <map>
#include <mutex>
#include <tuple>

namespace BotDispelObs
{
    namespace
    {
        struct Key
        {
            ObjectGuid Target;
            uint32 Aura = 0;
            ObjectGuid Caster;
            bool operator<(Key const& other) const { return std::tie(Target, Aura, Caster) < std::tie(other.Target, other.Aura, other.Caster); }
        };

        struct Application
        {
            uint64 Id = 0;
            uint32 AppliedMs = 0;
        };

        struct Ended
        {
            uint64 App = 0;
            uint32 Aura = 0;
            uint32 EndedMs = 0;
            char const* Why = "";
        };

        /// The auras the dispel effects of one cast have tried on one target so far.
        struct Pending
        {
            std::vector<Attempt> Attempts;
            uint32 Ms = 0;
        };

        std::mutex Lock;
        std::map<Key, Application> Open;
        std::map<std::pair<ObjectGuid, ObjectGuid>, Pending> Casts;     // (cast id, target)
        std::map<ObjectGuid, Ended> LastEnded;     // the target's most recent end
        uint64 NextId = 1;

        char const* TypeName(DispelType type)
        {
            switch (type)
            {
                case DISPEL_MAGIC:   return "magic";
                case DISPEL_CURSE:   return "curse";
                case DISPEL_DISEASE: return "disease";
                case DISPEL_POISON:  return "poison";
                case DispelType(BotDispelPlan::TYPE_BLEED): return "bleed";
                default:             return "other";
            }
        }

        /// A harmful application of a dispel type: `Unit::GetDispellableAuraList` offers a friendly dispeller the auras whose
        /// application is not positive, whatever its spell's own flags say.
        bool Dispellable(Player const* target, Aura const* aura)
        {
            SpellInfo const* const info = aura->GetSpellInfo();
            if (!info || !BotDispelPlan::PlannedType(info->Dispel))
                return false;
            AuraApplication const* const application = aura->GetApplicationOfTarget(target->GetGUID());
            return application && !application->IsPositive();
        }

        bool IsBot(Player const* player)
        {
            return player && player->GetSession() && player->GetSession()->IsBotSession();
        }

        /// A player of a party that holds a bot (or a bot itself).
        bool InBotParty(Player const* player)
        {
            if (!player)
                return false;
            if (IsBot(player))
                return true;
            if (Group const* const group = player->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (IsBot(reference.GetSource()))
                        return true;
            return false;
        }

        BotEvent Event(char const* type, Player* target)
        {
            BotEvent event("Combat", "dispel", type);
            if (IsBot(target))
                event.Bot(target);
            else
                event.Guid(target->GetGUID());
            return event;
        }
    }

    void OnApply(Player* target, Aura const* aura)
    {
        if (!target || !aura || !Dispellable(target, aura) || !InBotParty(target))
            return;
        SpellInfo const* const info = aura->GetSpellInfo();
        uint32 const now = GameTime::GetGameTimeMS();
        uint64 id;
        {
            std::lock_guard<std::mutex> guard(Lock);
            id = NextId++;
            Open[{ target->GetGUID(), info->Id, aura->GetCasterGUID() }] = { id, now };
        }
        Unit const* const caster = aura->GetCaster();
        Event("applied", target).By("framework").UInt("app", id).Str("target", target->GetName())
            .UInt("target_guid", target->GetGUID().GetCounter()).UInt("aura", info->Id).Str("aura_name", (*info->SpellName)[LOCALE_enUS])
            .Str("caster", caster ? caster->GetName() : "").UInt("caster_entry", caster ? caster->GetEntry() : 0)
            .Str("dispel_type", TypeName(DispelType(info->Dispel))).Int("duration_ms", aura->GetDuration()).UInt("applied_ms", now).Emit();
    }

    void OnRemove(Player* target, Aura const* aura, uint8 removeMode)
    {
        if (!target || !aura || !Dispellable(target, aura))
            return;
        SpellInfo const* const info = aura->GetSpellInfo();
        Application app;
        {
            std::lock_guard<std::mutex> guard(Lock);
            auto const found = Open.find({ target->GetGUID(), info->Id, aura->GetCasterGUID() });
            if (found == Open.end())
                return;
            app = found->second;
            Open.erase(found);
        }
        uint32 const now = GameTime::GetGameTimeMS();
        char const* const why = removeMode == AURA_REMOVE_BY_ENEMY_SPELL ? "dispel" : removeMode == AURA_REMOVE_BY_EXPIRE ? "expire"
            : removeMode == AURA_REMOVE_BY_DEATH ? "death" : "other";
        {
            std::lock_guard<std::mutex> guard(Lock);
            LastEnded[target->GetGUID()] = { app.Id, info->Id, now, why };
        }
        sBotRotationMgr->NoteDispelAuraEnd(target, aura, removeMode);
        Event("ended", target).By("framework").UInt("app", app.Id).Str("target", target->GetName())
            .UInt("target_guid", target->GetGUID().GetCounter()).UInt("aura", info->Id).Str("why", why).UInt("mode", removeMode)
            .Int("age_ms", int32(now - app.AppliedMs)).Emit();
    }

    void OnDispel(Unit* dispeller, uint32 spell, Unit* target, std::vector<Attempt> const& attempts, ObjectGuid castId, bool lastEffect, bool triggered)
    {
        Player* const bearer = target ? target->ToPlayer() : nullptr;
        Player* const caster = dispeller ? dispeller->ToPlayer() : nullptr;
        if (!bearer || !caster || !InBotParty(bearer))
            return;
        uint32 const now = GameTime::GetGameTimeMS();
        std::vector<Attempt> tried;
        {
            std::lock_guard<std::mutex> guard(Lock);
            Pending& pending = Casts[{ castId, bearer->GetGUID() }];
            pending.Ms = now;
            // The application is read now: a later effect of the cast finds the aura an earlier one removed already gone.
            for (Attempt attempt : attempts)
            {
                if (auto const found = Open.find({ bearer->GetGUID(), attempt.Aura, attempt.AuraCaster }); found != Open.end())
                {
                    attempt.App = found->second.Id;
                    attempt.AppliedMs = found->second.AppliedMs;
                }
                pending.Attempts.push_back(attempt);
            }
            if (!lastEffect)
                return;
            tried = std::move(pending.Attempts);
            Casts.erase({ castId, bearer->GetGUID() });
            for (auto itr = Casts.begin(); itr != Casts.end();)
                itr = now - itr->second.Ms > 10000 ? Casts.erase(itr) : std::next(itr);
        }
        // The controller's dispel order board takes the cast's outcome first: the rows name the order it closed.
        std::vector<BotDispelPlan::Attempt> aimed;
        for (Attempt const& attempt : tried)
            aimed.push_back({ attempt.Aura, attempt.AuraCaster, attempt.Removed });
        uint64 const orderId = sBotRotationMgr->NoteDispelOutcome(dispeller, spell, target, aimed, triggered);
        auto const emit = [&](uint64 appId, uint32 appliedMs, Attempt const* attempt, Ended const* last)
        {
            BotEvent event = Event("cast", bearer);
            event.By(IsBot(caster) ? "bot" : "framework").UInt("app", appId).Str("dispeller", caster->GetName())
                .UInt("dispeller_guid", caster->GetGUID().GetCounter()).UInt("spell", spell).Str("target", bearer->GetName())
                .UInt("target_guid", bearer->GetGUID().GetCounter()).UInt("aura", attempt ? attempt->Aura : 0)
                .Str("result", !attempt ? "nothing" : attempt->Removed ? "removed" : "resisted").UInt("order_id", orderId).UInt("triggered", triggered ? 1 : 0)
                .Int("since_applied_ms", appId ? int32(now - appliedMs) : -1);
            if (last)
                event.UInt("last_end_app", last->App).UInt("last_end_aura", last->Aura).Str("last_end_why", last->Why)
                    .Int("last_end_ago_ms", int32(now - last->EndedMs));
            event.Emit();
        };
        if (tried.empty())
        {
            Ended last;
            bool have = false;
            {
                std::lock_guard<std::mutex> guard(Lock);
                if (auto const found = LastEnded.find(bearer->GetGUID()); found != LastEnded.end())
                {
                    last = found->second;
                    have = true;
                }
            }
            emit(0, 0, nullptr, have ? &last : nullptr);
            return;
        }
        for (Attempt const& attempt : tried)
        {
            emit(attempt.App, attempt.AppliedMs, &attempt, nullptr);
        }
    }
}
