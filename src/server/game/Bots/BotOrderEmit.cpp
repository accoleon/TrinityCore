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
#include "BotBurstPlan.h"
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
                        .UInt("rank", order.Kick.Priority).Real("cost", order.Kick.Cost).UInt("ordinal", order.Kick.Ordinal).Bool("step_in", order.Kick.StepIn)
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
                        .UInt("candidates", order.External.Candidates).UInt("driver_spell", order.External.DriverSpell)
                        .Int("cross_in_ms", order.External.CrossMs ? Diff(order.External.CrossMs, order.StateMs) : -1)
                        .Bool("answers", order.External.Answers).Str("waited", order.External.Waited);
                    break;
                case OrderKind::Dispel:
                    event.Str("target", order.Dispel.TargetName).UInt("aura", order.Dispel.Aura)
                        .UInt("aura_caster", order.Dispel.AuraCaster.GetCounter()).UInt("dispel_type", order.Dispel.Type)
                        .UInt("tier", order.Dispel.Tier).Int("need_age_ms", own ? 0 : Diff(order.StateMs, order.Dispel.NeedSinceMs))
                        .Real("loss_pct", order.Dispel.LossPct).Real("lowered_pct", order.Dispel.LoweredPct)
                        .UInt("candidates", order.Dispel.Candidates);
                    break;
                case OrderKind::Soak:
                    event.UInt("caster_guid", order.Soak.Caster.GetCounter()).UInt("cast_id", order.Soak.CastId.GetCounter())
                        .Str("role", order.Soak.Marked ? "marked" : "soaker").UInt("rank", order.Soak.Rank)
                        .UInt("planned", order.Soak.Planned).Bool("side", order.Soak.Side).Bool("second", order.Soak.Second).Real("radius", order.Soak.Radius)
                        .Real("distance", order.Soak.DistanceYd).Int("land_in_ms", Diff(order.Soak.LandMs, order.StateMs));
                    if (order.Soak.HitLossPct > 0.0f)
                        event.UInt("hit_in_ms", order.Soak.HitInMs).Real("hit_loss_pct", order.Soak.HitLossPct).Real("lowest_pct", order.Soak.LowestPct);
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
                    if (order.Pick.ClosedBy != Reason::None)
                        event.Str("closed_by", ReasonName(order.Pick.ClosedBy));
                    break;
                case OrderKind::Tank:
                    event.Str("role", TankRoleName(order.Tank.Role)).Str("boss", order.Tank.BossName).Str("from", order.Tank.FromName)
                        .UInt("from_stacks", order.Tank.FromStacks).Str("why", order.Tank.Why).Real("close", order.Tank.CloseYd)
                        .Real("spot_x", order.Tank.X).Real("spot_y", order.Tank.Y).Real("radius", order.Tank.Radius)
                        .Int("land_in_ms", order.Tank.LandMs ? Diff(order.Tank.LandMs, order.StateMs) : 0)
                        .Int("deadline_in_ms", order.Tank.DeadlineMs ? Diff(order.Tank.DeadlineMs, order.StateMs) : 0)
                        .Real("land_yd", order.Tank.LandYd);
                    if (!order.Tank.Beside.IsEmpty())
                        event.UInt("beside_guid", order.Tank.Beside.GetCounter()).UInt("beside_entry", order.Tank.Beside.GetEntry());
                    if (order.Tank.HasPlace)
                        event.Real("place_x", order.Tank.PlaceX).Real("place_y", order.Tank.PlaceY).Real("side", order.Tank.Side);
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
                case OrderKind::Blow:
                    event.UInt("driver_spell", order.Blow.Spell).Int("land_in_ms", Diff(order.Blow.LandMs, order.StateMs)).Real("damage", order.Blow.Damage)
                        .Real("max", order.Blow.Max).Real("health", order.Blow.Health).Real("absorb", order.Blow.Absorb).Real("before", order.Blow.Before)
                        .Real("need", order.Blow.Need).Real("short", order.Blow.Short).Bool("beyond", order.Blow.Beyond);
                    break;
                case OrderKind::Guard:
                    event.Str("cover", BotBurstPlan::CoverName(BotBurstPlan::Cover(order.Burst.For)));
                    [[fallthrough]];
                case OrderKind::Burst:
                    event.UInt("window", order.Burst.Window).UInt("window_step", order.Burst.Step)
                        .Str("action", BotBurstPlan::ActionName(BotBurstPlan::Action(order.Burst.Action))).UInt("offset_ms", order.Burst.OffsetMs)
                        .Int("from_window_ms", Diff(order.StateMs, order.Burst.StartMs)).Int("late_ms", Diff(order.StateMs, order.Burst.FireAtMs))
                        .Str("held", order.Burst.Held).Bool("own_cast", order.Burst.Own).Bool("again", order.Burst.Again);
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
                case OrderKind::Gate:
                    event.Str("step", GateStepName(order.Gate.Step)).UInt("boss", order.Gate.BossEntry)
                        .Str("use_type", order.Gate.UseType == 1 ? "gameobject" : "creature")
                        .UInt("spawn", order.Gate.SpawnKey & 0xFFFFFFFFFFFFFFull).UInt("world_state", order.Gate.WsId)
                        .Real("spot_x", order.Gate.X).Real("spot_y", order.Gate.Y).Int("age_ms", Diff(order.StateMs, order.IssuedMs))
                        .Bool("errand", order.Gate.Errand);
                    break;
                case OrderKind::Hold:
                    event.Str("asker", order.Hold.Asker).UInt("need_ms", order.Hold.NeedMs).UInt("bound_ms", order.Hold.BoundMs)
                        .Int("left_ms", order.Hold.UntilMs ? Diff(order.Hold.UntilMs, order.StateMs) : 0)
                        .Real("spot_x", order.Hold.X).Real("spot_y", order.Hold.Y).Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::Pull:
                    event.Str("picker", order.Pull.Picker).UInt("pull_n", order.Pull.PullN).UInt("pack", order.Pull.Pack)
                        .UInt("route_pull", order.Pull.RoutePull).Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::Forces:
                    event.UInt("route_pull", order.Forces.Pull).UInt("into", order.Forces.Into).UInt("before", order.Forces.Before)
                        .UInt("boss", order.Forces.Boss).UInt("forces", order.Forces.Forces).UInt("creatures", order.Forces.Creatures)
                        .UInt("missing", order.Forces.Missing).Real("way_s", order.Forces.WaySec).Real("fight_s", order.Forces.FightSec)
                        .Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::PullChain:
                    event.Str("step", ChainStepName(order.Chain.Step)).UInt("chain", order.Chain.ChainId)
                        .Real("spot_x", order.Chain.X).Real("spot_y", order.Chain.Y).Bool("at_point", order.Chain.AtPoint)
                        .Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::Passage:
                    event.UInt("passage", order.Passage.Id).UInt("before_pull", order.Passage.BeforePull).Str("means", order.Passage.Means)
                        .Real("nearest_yd", order.Passage.NearestYd).Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::Place:
                    event.Str("role", PositionRoleName(order.Position.Role)).Str("need", order.Position.Need)
                        .Real("spot_x", order.Position.X).Real("spot_y", order.Position.Y)
                        .Int("deadline_in_ms", Diff(order.Position.DeadlineMs, order.StateMs)).Real("travel", order.Position.TravelYd)
                        .Real("nearest_member_yd", order.Position.ClearYd).Bool("late", order.Position.Late).Bool("dying", order.Position.Dying)
                        .Int("age_ms", Diff(order.StateMs, order.IssuedMs));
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
                case OrderKind::Prep:
                    event.Str("step", PrepStepName(order.Prep.Step)).Str("detail", order.Prep.Detail).UInt("item", order.Prep.Item)
                        .Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
                case OrderKind::Shelter:
                    event.Int("shelter", order.Shelter.Index).UInt("place", order.Shelter.Place).UInt("cycle", order.Shelter.Cycle)
                        .Str("via", order.Shelter.Via).Real("spot_x", order.Shelter.X).Real("spot_y", order.Shelter.Y)
                        .Real("spot_z", order.Shelter.Z).Real("path_yd", order.Shelter.PathYd).UInt("eta_ms", order.Shelter.EtaMs)
                        .Bool("arrived", order.Shelter.Arrived).Bool("wait", order.Shelter.Wait).Bool("round", order.Shelter.HasLeg);
                    break;
                case OrderKind::Cross:
                    event.Str("step", CrossStepName(order.Cross.Step)).UInt("link", order.Cross.LinkId).Str("link_kind", order.Cross.LinkKind)
                        .Str("asker", order.Cross.Asker).UInt("use_entry", order.TargetEntry)
                        .Real("near_x", order.Cross.NearX).Real("near_y", order.Cross.NearY).Real("near_z", order.Cross.NearZ)
                        .Real("far_x", order.Cross.FarX).Real("far_y", order.Cross.FarY).Real("far_z", order.Cross.FarZ)
                        .Bool("chain", order.Cross.Chain).Int("age_ms", Diff(order.StateMs, order.IssuedMs));
                    break;
            }
            event.Emit();
        }
    }
}
