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

#include "BotOrderEmit.h"
#include "BotEventLog.h"
#include <cmath>
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace BotOrder
{
    void EmitChanges(Board& board, Map const* map)
    {
        if (!board.HasChanges())
            return;
        for (Change const& order : board.TakeChanges())
        {
            BotEvent event("Group", "controller", "order");
            if (Player const* const player = map ? ObjectAccessor::GetPlayer(map, order.Bot) : nullptr)
                event.Bot(player);
            else
                event.Guid(order.Bot);
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
            event.By("framework").UInt("order_id", order.Id).Str("kind", KindName(order.Kind)).Str("bot", order.BotName)
                .UInt("party", order.Party.GetCounter()).UInt("target_guid", order.Target.GetCounter())
                .UInt("target_entry", order.TargetEntry).UInt("spell", order.Spell)
                .Str("spell_name", info ? (*info->SpellName)[LOCALE_enUS] : "")
                .Str("state", StateName(order.State)).Str("reason", ReasonName(order.Why))
                .UInt("attempt", order.Attempt).UInt("replaces", order.Replaces);
            // The pull plan entry the order carries out: planned (an entry), unplanned (a plan with no entry), or no plan.
            if (order.PlanVersion)
                event.UInt("plan_entry", order.PlanEntry).UInt("plan_version", order.PlanVersion)
                    .Str("plan", order.PlanEntry ? "planned" : "unplanned").Bool("plan_same_bot", order.PlanSameBot);
            bool const own = order.Why == Reason::Own;
            switch (order.Kind)
            {
                case OrderKind::Kick:
                    event.UInt("caster_guid", order.Target.GetCounter()).UInt("caster_entry", order.TargetEntry)
                        .UInt("cast_id", order.Kick.CastId.GetCounter()).UInt("kick_spell", order.Kick.KickSpell)
                        .UInt("rank", order.Kick.Priority).UInt("ordinal", order.Kick.Ordinal).Bool("step_in", order.Kick.StepIn)
                        .Int("due_in_ms", Diff(order.Kick.DueMs, order.StateMs)).Int("end_in_ms", Diff(order.Kick.EndMs, order.StateMs));
                    break;
                case OrderKind::Tactic:
                    event.Str("verb", VerbName(order.Tactic.Verb)).UInt("link", order.Tactic.Link)
                        .Int("fire_in_ms", Diff(order.Tactic.FireAtMs, order.StateMs))
                        .Int("deadline_in_ms", Diff(order.Tactic.DeadlineMs, order.StateMs))
                        .Int("cover_end_in_ms", order.Tactic.CoverEndMs ? Diff(order.Tactic.CoverEndMs, order.StateMs) : 0);
                    break;
                case OrderKind::GroupCooldown:
                    event.UInt("rank", order.Cooldown.Rank).UInt("window_id", own ? 0 : order.Cooldown.WindowKey)
                        .Str("driver", own ? "" : WindowKindName(order.Cooldown.Window)).UInt("driver_spell", order.Cooldown.DriverSpell)
                        .Int("window_start_in_ms", own ? 0 : Diff(order.Cooldown.WindowStartMs, order.StateMs))
                        .Int("window_end_in_ms", own ? 0 : Diff(order.Cooldown.WindowEndMs, order.StateMs));
                    break;
                case OrderKind::External:
                    event.Str("target", order.External.TargetName).Str("need", own ? "" : NeedName(order.External.Need))
                        .Int("need_age_ms", own ? 0 : Diff(order.StateMs, order.External.NeedSinceMs))
                        .Real("projected_pct", order.External.ProjectedPct).UInt("recovery_ms", order.External.RecoveryMs)
                        .UInt("candidates", order.External.Candidates);
                    break;
                case OrderKind::Dispel:
                    event.Str("target", order.Dispel.TargetName).UInt("aura", order.Dispel.Aura)
                        .UInt("aura_caster", order.Dispel.AuraCaster.GetCounter()).UInt("dispel_type", order.Dispel.Type)
                        .UInt("tier", order.Dispel.Tier).Int("need_age_ms", own ? 0 : Diff(order.StateMs, order.Dispel.NeedSinceMs))
                        .UInt("candidates", order.Dispel.Candidates);
                    break;
                case OrderKind::Soak:
                    event.UInt("caster_guid", order.Soak.Caster.GetCounter()).UInt("cast_id", order.Soak.CastId.GetCounter())
                        .Str("role", order.Soak.Marked ? "marked" : "soaker").UInt("rank", order.Soak.Rank)
                        .UInt("planned", order.Soak.Planned).Real("radius", order.Soak.Radius)
                        .Real("distance", order.Soak.DistanceYd).Int("land_in_ms", Diff(order.Soak.LandMs, order.StateMs));
                    break;
                case OrderKind::WalkOut:
                case OrderKind::Stand:
                    event.Str("role", PositionRoleName(order.Position.Role)).UInt("cast_id", order.Position.CastId.GetCounter())
                        .Real("spot_x", order.Position.X).Real("spot_y", order.Position.Y).Real("tolerance", order.Position.ToleranceYd)
                        .Int("deadline_in_ms", Diff(order.Position.DeadlineMs, order.StateMs)).Real("bearing", order.Position.Bearing)
                        .Real("radius", order.Position.RadiusYd).UInt("slot", order.Position.Slot).UInt("of", order.Position.Of)
                        .Bool("edge", order.Position.Edge).Real("travel", order.Position.TravelYd).Real("clear", order.Position.ClearYd)
                        .UInt("other_guid", order.Position.Other.GetCounter());
                    break;
                case OrderKind::Spread:
                case OrderKind::Stack:
                    event.Str("role", PositionRoleName(order.Position.Role)).UInt("cast_id", order.Position.CastId.GetCounter())
                        .Str("bearer", order.Target == order.Bot ? order.BotName : "").UInt("bearer_guid", order.Target.GetCounter())
                        .UInt("area_spell", order.Position.AreaSpell).Real("area_yd", order.Position.AreaYd)
                        .Real("spot_x", order.Position.X).Real("spot_y", order.Position.Y).Real("tolerance", order.Position.ToleranceYd)
                        .Int("land_in_ms", Diff(order.Position.DeadlineMs, order.StateMs)).UInt("slot", order.Position.Slot)
                        .UInt("of", order.Position.Of).Real("travel", order.Position.TravelYd).Real("clear", order.Position.ClearYd)
                        .Bool("land_seen", order.Position.LandSeen)
                        .Real("land_spot_yd", order.Position.LandSeen ? std::hypot(order.Position.LandX - order.Position.X, order.Position.LandY - order.Position.Y) : -1.0f)
                        .UInt("hits", order.Position.Hits).UInt("other_hits", order.Position.OtherHits);
                    break;
                case OrderKind::Target:
                    event.Str("target", order.Pick.TargetName).Str("role", TargetRoleName(order.Pick.Role))
                        .UInt("damage", order.Pick.Damage).UInt("share", order.Pick.Share).UInt("need_rate", order.Pick.NeedRate)
                        .UInt("eta_ms", order.Pick.EtaMs)
                        .Int("first_damage_in_ms", order.Pick.FirstDamageMs ? Diff(order.Pick.FirstDamageMs, order.IssuedMs) : -1);
                    break;
                case OrderKind::Tank:
                    event.Str("role", TankRoleName(order.Tank.Role)).Str("boss", order.Tank.BossName).Str("from", order.Tank.FromName)
                        .UInt("from_stacks", order.Tank.FromStacks).Str("why", order.Tank.Why).Real("close", order.Tank.CloseYd)
                        .Real("spot_x", order.Tank.X).Real("spot_y", order.Tank.Y).Real("radius", order.Tank.Radius)
                        .Int("land_in_ms", order.Tank.LandMs ? Diff(order.Tank.LandMs, order.StateMs) : 0)
                        .Int("deadline_in_ms", order.Tank.DeadlineMs ? Diff(order.Tank.DeadlineMs, order.StateMs) : 0)
                        .Real("land_yd", order.Tank.LandYd);
                    break;
                case OrderKind::BattleRes:
                    event.Str("target", order.Res.TargetName).Str("target_role", MemberRoleName(order.Res.TargetRole))
                        .Str("raiser_role", MemberRoleName(order.Res.RaiserRole))
                        .Int("dead_for_ms", order.Res.DiedMs ? Diff(order.StateMs, order.Res.DiedMs) : -1)
                        .UInt("charges", order.Res.Charges).UInt("in_flight", order.Res.InFlight)
                        .UInt("candidates", order.Res.Candidates).UInt("dead", order.Res.Dead);
                    break;
                case OrderKind::Defensive:
                    event.UInt("caster_guid", order.Defense.Caster.GetCounter()).UInt("driver_spell", order.Defense.DriverSpell)
                        .Int("land_in_ms", order.Defense.LandMs ? Diff(order.Defense.LandMs, order.StateMs) : 0)
                        .Int("fire_in_ms", order.Defense.FireAtMs ? Diff(order.Defense.FireAtMs, order.StateMs) : 0)
                        .Int("fired_lead_ms", order.Defense.FiredMs ? Diff(order.Defense.LandMs, order.Defense.FiredMs) : 0)
                        .Real("projected_pct", order.Defense.ProjectedPct).UInt("duration_ms", order.Defense.DurationMs)
                        .UInt("recovery_ms", order.Defense.RecoveryMs);
                    break;
                case OrderKind::Lust:
                    event.UInt("boss_guid", order.Target.GetCounter()).UInt("plan_at_ms", order.Lust.PlanAtMs)
                        .Int("from_pull_ms", order.Lust.PullMs ? Diff(order.StateMs, order.Lust.PullMs) : -1)
                        .Int("fire_in_ms", order.Lust.FireAtMs ? Diff(order.Lust.FireAtMs, order.StateMs) : 0)
                        .Int("fired_from_pull_ms", order.Lust.FiredMs && order.Lust.PullMs ? Diff(order.Lust.FiredMs, order.Lust.PullMs) : -1)
                        .UInt("buffed", order.Lust.Buffed).UInt("candidates", order.Lust.Candidates);
                    break;
                case OrderKind::Keystone:
                    event.Str("step", KeystoneStepName(order.Key.Step)).Str("detail", order.Key.Detail).UInt("tries", order.Key.Tries);
                    if (order.Key.Step == KeystoneStep::Walk)
                        event.Real("spot_x", order.Key.X).Real("spot_y", order.Key.Y).Real("reach", order.Key.ReachYd);
                    else if (order.Key.Step == KeystoneStep::Insert)
                        event.Int("fire_in_ms", order.Key.FireAtMs ? Diff(order.Key.FireAtMs, order.StateMs) : 0);
                    else if (order.Key.Step == KeystoneStep::Answer)
                        event.Bool("ready", order.Key.Ready);
                    break;
                case OrderKind::Boon:
                    event.UInt("boss", order.Boon.BossEntry).Str("use_type", order.Boon.UseType == 1 ? "gameobject" : "creature")
                        .UInt("spawn", order.Boon.SpawnId).UInt("aura", order.Boon.Aura).Bool("meets", order.Boon.Meets)
                        .UInt("try", order.Boon.Try).UInt("lacking", order.Boon.Lacking)
                        .Real("spot_x", order.Boon.X).Real("spot_y", order.Boon.Y);
                    break;
                case OrderKind::PullWalk:
                    event.UInt("pull_n", order.Walk.PullN).UInt("leg", order.Walk.Leg).UInt("legs", order.Walk.Legs)
                        .UInt("waypoints_n", order.Walk.Waypoints.size()).UInt("reached", order.Walk.Next)
                        .Bool("open", order.Walk.Open).Bool("hold", order.Walk.Hold);
                    break;
                case OrderKind::Recovery:
                    event.Str("step", RecoveryStepName(order.Recovery.Step)).Bool("wipe", order.Recovery.Wipe)
                        .Real("spot_x", order.Recovery.X).Real("spot_y", order.Recovery.Y).Real("spot_z", order.Recovery.Z)
                        .UInt("route_at", order.Recovery.RouteAt).UInt("route_goal", order.Recovery.RouteGoal)
                        .UInt("route_points", order.Recovery.RouteSize).Str("detail", order.Recovery.Detail);
                    break;
            }
            event.Emit();
        }
    }
}
