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

#ifndef TRINITYCORE_BOT_BURST_ORDERS_H
#define TRINITYCORE_BOT_BURST_ORDERS_H

#include "BotBurstPlan.h"
#include "BotTankAt.h"
#include "ObjectGuid.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class BotInstanceController;
class Map;
class Player;
class SpellInfo;
class Unit;

/// The two planned lanes of the instance's order board (`BotBurstPlan`). A party on a keystone route with a burst plan (`bot_dungeon_burst`)
/// presses its major cooldowns, damage potions, on-use trinkets and raid haste in the plan's windows, one order a member and step
/// (`BotOrder::OrderKind::Burst`), in the plan's order and at its times; one with a guard plan (`bot_dungeon_guard`) its defensives, externals,
/// healing cooldowns, health potions and healthstones the same way (`OrderKind::Guard`).
///
/// The damage dealers' burst at a stand is one decision for the party: the controller opens the window once, with the pack gathered at the tank
/// (`BotBurstPlan::Gathers`), and issues their steps from that moment. A pack that never gathers leaves it closed. The steps of the tank and the healer and
/// the raid haste go out from the stand itself: they carry the party while the pack closes, as in the logs. While the window lasts the damage dealers have no
/// target they would leave the pack for (`PackFirst`).
///
/// The controller's tick (`Plan`) opens the windows as their anchors happen, issues the orders and closes the ones that ran out. The
/// member's rotation tick tries its due steps before its own rows (`BotRotationMgr::RunBurstOrders`); the raid haste goes out through the lust
/// lane (`HasteDue`, read by `BotLustOrders`). What the next window needs is kept from the rotation's rows (`Holds`); a row that spends it on
/// a member's life still casts it, and the order then takes that cast as its own. A press the plan does not name is the rotation's as before.
///
/// The guard plan's spells are kept from the reactive orders too (`GuardKeptMs`), but for a member that dies without one. A guard step whose
/// member is dead or without its spell goes to another member with one of the same kind, and that order names the one it replaces.
class TC_GAME_API BotBurstOrders
{
public:
    /// How one press of one member has come back so far.
    struct Recovery
    {
        uint32 SinceMs = 0;             // it has been away since then (0: it is ready)
        double LastSec = 0.0;           // how long it was away the last two times
        double BeforeSec = 0.0;
    };

    /// Where a party is in one of its plans.
    struct Track
    {
        std::shared_ptr<BotBurstPlan::Plan const> Plan;
        std::vector<BotBurstPlan::Progress> Progress;           // bot-state: owner Track
        std::map<uint32, double> AnchorInSec;                   // bot-state: owner Track - the windows ahead -> their anchor's projected time
        std::set<uint32> Larger;                                // bot-state: owner Track - those of them at a gather larger than the fight now, which is safe
        std::map<std::pair<ObjectGuid, std::pair<uint8, uint32>>, Recovery> Recoveries;     // bot-state: owner Track - (member, press)
        /// The steps a member lost: to its death, ordered again at the next stand no window opens at, or because it was still on its way
        /// (true), ordered again as it reaches the fight of the same window.
        std::map<std::pair<ObjectGuid, std::pair<uint32, uint32>>, bool> Missed;             // bot-state: owner Track - (member, (window, step))
        uint32 MissedStandMs = 0;                               // the stand they were last ordered at
    };

    struct PartyState
    {
        uint32 MapId = 0;
        uint32 RouteId = 0;
        std::array<Track, BotBurstPlan::KINDS> Tracks;          // bot-state: owner PartyState - by `BotBurstPlan::Kind`
        std::map<uint32, uint32> Stands;                        // bot-state: owner PartyState - the route pulls that stand -> since when
        std::map<uint32, uint32> Parts;                         // bot-state: owner PartyState - the pulls away or dead while their gather stands
        std::set<uint32> Fighting;                              // bot-state: owner PartyState - the route pulls in the fight
        std::set<uint32> Gathering;                             // bot-state: owner PartyState - every route pull of the gathers in the fight, drawn yet or not
        std::map<uint32, uint32> Bosses;                        // bot-state: owner PartyState - the bosses in the fight -> their first blow
        BotBurstPlan::Pack Pack;                                // the pack at the stand, as the damage dealers' burst waits for it
        std::set<ObjectGuid> AtPack;                            // bot-state: owner PartyState - its creatures at the tank
        uint32 PackChainMs = 0;                                 // the start of the gather Pack.Most is of (0: of none)
        uint32 CarriedBoss = 0;                                 // the boss the creatures in the fight or in the gather are drawn into (0: none)
        double CarriedInSec = -1.0;                             // the seconds until his first blow by the way to him (negative: not known)
        uint32 PackStandMs = 0;                                 // since when the tank has stood with it (0: it does not)
        uint32 PackStoodMs = 0;                                 // when the tank first stood with it (0: not yet)
        std::map<ObjectGuid, uint32> PackCame;                  // bot-state: owner PartyState - its creatures -> when each came to the fight
        uint32 ProjectedMs = 0;                                 // when that was read
        uint32 FightMs = 0;                                     // a creature last fought the party
        bool Wiped = false;

        Track& Of(BotBurstPlan::Kind kind) { return Tracks[std::size_t(kind)]; }
        Track const& Of(BotBurstPlan::Kind kind) const { return Tracks[std::size_t(kind)]; }
    };

    struct State
    {
        std::map<ObjectGuid, PartyState> Parties;               // bot-state: owner State
    };

    /// (Re)load `characters.bot_dungeon_burst` and `bot_dungeon_guard`; at world init and by `.bots navlinks reload`. Swapped whole.
    static void Load(bool reload = false);

    /// The controller's tick, before the lust lane's.
    static void Plan(BotInstanceController& controller, Map* map);

    /// Whether the plan of \a group's route names the moments of its raid haste, and whether one is due now; nothing without such a plan.
    static std::optional<bool> HasteDue(BotInstanceController& controller, ObjectGuid group);
    /// Whether \a bot's health potion or healthstone, or its spell of the guard plan, is kept for its next planned use: a use now would not be
    /// back for it. The ms until that use; nothing when it is free. \a controller is \a bot's instance's, held by the caller.
    static std::optional<uint32> GuardKeptMs(BotInstanceController& controller, Player const* bot, BotBurstPlan::Action what, uint32 spell);
    static std::optional<uint32> GuardKeptMs(Player const* bot, BotBurstPlan::Action what, uint32 spell);
    /// Whether \a spell is an immunity \a bot takes a boss's circle with (`BotSoakPlan::SideShells`) and that boss is fought or comes before the
    /// immunity is back: neither the guard plan nor its rotation spends it, but for a death that is near.
    static bool KeptForSoak(Player const* bot, uint32 spell);
    /// Whether \a bot keeps \a spell, which its rotation presses whenever it is ready, for the encounter boss the party is about to fight, or the
    /// stand at which its plan has the raid haste (`BotBurstPlan::KeptForBoss`), a damage dealer's also while that opening outweighs a use on
    /// what fights now (`BotBurstPlan::Outweighs`).
    static bool BossNear(Player const* bot, uint32 spell);
    /// Whether the guard plan of \a bot's party names \a spell for the bot's specialization; nothing without a plan that names any press for it.
    static std::optional<bool> GuardNames(Player const* bot, uint32 spell);
    /// When the guard plan's cooldowns that cover the whole party still go out in the fight of \a group: ms from now, each that its member has
    /// back by then. Empty without a plan.
    static std::vector<uint32> PartyCoversIn(BotInstanceController& controller, Map* map, ObjectGuid group);
    /// The id the party's burst plan knows \a bot's button \a spell by: \a cast, the spell the button gives in its place, when the plan names
    /// that one and not the button (Ascendance on the Doom Winds button), else \a spell.
    static uint32 PlannedId(Player const* bot, uint32 spell, uint32 cast);
    /// Whether \a bot's press \a what (\a spell for a cooldown) is kept from its rotation, for an order it has or for a window ahead;
    /// nothing when its party's plan does not name the press for its specialization.
    static std::optional<bool> Holds(Player const* bot, BotBurstPlan::Action what, uint32 spell);
    /// The ms until \a bot's next planned press of \a spell: 0 from the moment its window's stand or boss is there, nothing when the plan
    /// names none ahead or its time is not known.
    static std::optional<uint32> PressInMs(Player const* bot, uint32 spell);
    /// Whether \a bot, a damage dealer, goes to no cast of \a caster: it has a press to make on the pack at the tank, which \a caster stands away from
    /// (`BotBurstPlan::StaysForBurst`).
    static bool StaysAtPack(Player const* bot, Unit const* caster);
    /// The planned spell \a cast would leave \a bot without the resource for while its order is near or due; 0: none.
    static uint32 LeftShort(Player const* bot, SpellInfo const* cast);

    /// One step \a bot tries now.
    struct Press
    {
        uint64 Id = 0;
        BotBurstPlan::Action What = BotBurstPlan::Action::Spell;
        uint32 Spell = 0;
        uint32 LateMs = 0;
        bool InReach = false;           // the member's strikes reach what the window is for: the pack at the tank, else any enemy
        ObjectGuid Target;              // the member it is cast on (empty: the bot itself, or no target)
        BotBurstPlan::Cover For = BotBurstPlan::Cover::Self;    // of a guard step
        bool BossMoment = false;        // its window hangs on a boss
    };
    static std::vector<Press> DueOf(Player const* bot, BotBurstPlan::Kind kind);
    /// Whether the damage dealers of \a group have the pack at the tank before any other target now (`BotBurstPlan::PackFirst`).
    static bool PackFirst(BotInstanceController& controller, ObjectGuid group);
    /// The creatures that fight \a group beside a boss, and whether they are at its tank (`BotBurstPlan::Gathers`), which need not stand.
    static BotTankAt::Carried CarriedPack(BotInstanceController& controller, ObjectGuid group);
    /// Whether a pack stands at the tank of \a group and fights the party.
    static bool PackStands(BotInstanceController& controller, ObjectGuid group);
    /// Whether \a bot has an open order for \a what whose moment comes no later than \a byMs.
    static bool OrderedBy(Player const* bot, BotBurstPlan::Action what, uint32 byMs);
    /// What stopped \a bot's try of the order \a id.
    static void NoteHeld(Player const* bot, uint64 id, std::string held);
    /// \a bot has pressed \a what: its open order for it is fired. \a own: a row of its rotation, or a reactive order, did it.
    static void NotePress(Player const* bot, BotBurstPlan::Action what, uint32 spell, bool own);
};

#endif // TRINITYCORE_BOT_BURST_ORDERS_H
