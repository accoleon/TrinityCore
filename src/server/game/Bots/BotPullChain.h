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

#ifndef TRINITYCORE_BOT_PULL_CHAIN_H
#define TRINITYCORE_BOT_PULL_CHAIN_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <set>
#include <vector>

/// A chained pull (`characters.bot_dungeon_pull_chain`): the puller draws several packs one after the other and the party fights
/// them at one stand. The lane that runs it is `BotPullChainOrders`.
namespace BotPullChain
{
    /// The stand of a chained gather (`bot_dungeon_chain_stand`, the guide's `stand chain` lines). `Party`: the members
    /// wait at `Pos` and the puller brings the pack there; `Tank`: the puller stands where it drew its last pack and the
    /// members come to it, or with a place at `Pos` (`Placed`): it draws the pack beside the place as it walks to it, and the party
    /// goes with it all the way. A chain without a line: the puller brings the pack back to the members' wait point on its trail.
    enum class StandKind : uint8 { None = 0, Party = 1, Tank = 2 };

    struct Stand
    {
        StandKind Kind = StandKind::None;
        Position Pos;
        /// Spawns a member other than the tank tags and brings to a `Party` stand while the tank draws the rest.
        std::vector<uint64> Tags;

        /// A `Tank` stand with a place of its own.
        bool Placed() const { return Kind == StandKind::Tank && (Pos.GetPositionX() != 0.0f || Pos.GetPositionY() != 0.0f); }
        /// Its place, for a `Party` stand and a placed `Tank` one; null else.
        Position const* Place() const { return Kind == StandKind::Party || Placed() ? &Pos : nullptr; }
    };

    /// The chained pull of one run; the instance controller holds it with the run (`BotDungeonMgr::Run::Chain`).
    struct State
    {
        /// The chained pull being gathered (`bot_dungeon_pull_chain`): the tank walks to each of its spawns that is not
        /// fighting the party yet while the members wait at the stop point (where the pull opened); 0 = none.
        uint32 ChainId = 0;
        /// The guide's chain, or the carried boss's, the gather is of: \a ChainId, but of a pull brought to a fight, whose \a ChainId is its own, the
        /// chain the pull is a part of (0: of none). The capacity lane's choice and \a ChainsDone hold this one.
        uint32 GuideChain = 0;
        bool ChainGathering = false;
        uint32 ChainStartMs = 0;
        /// When the gather's first creature fought the party (0: none yet), and what the jail waits had taken by then.
        uint32 ContactMs = 0;
        uint32 ContactHeldMs = 0;
        /// What the walk to the gather's first creature has stood for a patrol or in a shelter (`BotPullChainRules::WalkWaited`), and the last look.
        uint32 WalkWaitMs = 0;
        uint32 WalkTickMs = 0;
        float ChainStopX = 0.0f;
        float ChainStopY = 0.0f;
        float ChainStopZ = 0.0f;
        ObjectGuid ChainTarget;
        uint32 ChainTargetSinceMs = 0;
        /// The tank's walk since the gather began (a point every `BotPullChainRules::TRAIL_STEP_YD`, the stop point first),
        /// and the point of it the members wait at: the newest one far enough behind the tank and outside every creature
        /// not fighting the party; the members walk the trail up to it.
        std::vector<Position> ChainTrail;   // bot-state: owner State
        Position ChainWait;
        /// The party fights a gathered chained pull: set at the gather's end, cleared with the pack.
        bool ChainFighting = false;
        uint32 ChainWaitIdx = 0;
        uint32 ChainWaitMs = 0;
        /// The newest clear point of the trail behind the puller, where the members go with it while it draws, and to a `Party` stand until it is there or
        /// comes back past them; of this gather only while FollowSet.
        Position FollowPos;
        bool FollowSet = false;
        uint32 FollowIdx = 0;
        uint32 FollowMs = 0;
        uint64 FollowHeldBy = 0;     // what kept the members' point far behind the puller when a row was last written: a spawn, 1 for ground, 0 nothing
        /// Where the members wait while the puller fetches a pack beside a patrol's walk, off the whole of that walk, and the draw it was chosen for
        /// (`BotPatrolOrders::PlaceParty`); of this gather only while PartyPlaceSet. The puller goes alone, or with \a Escort, a melee damage
        /// dealer that no patrol meets either; one that left it does not go again.
        Position PartyPlace;
        Position PartyPlaceDraw;
        float PartyPlaceYd = 0.0f;      // the way there with the puller; the members follow it until it has come that far
        float PartyPlaceLeftYd = 0.0f;  // what the puller has left of that way
        bool PartyPlaceAsked = false;
        bool PartyPlaceSet = false;
        ObjectGuid Escort;
        bool EscortLeft = false;
        /// Each member's wait (`BotPullChainOrders::MemberWaitOf`): which point it was last (a row is written when it changes), and its
        /// own way to the stand off the tank's trail, in yards (negative: it takes the trail), looked at \a WayMs.
        enum class MemberAt : uint8 { None, WaitPoint, Stays, Stand, Follows };
        struct MemberWay
        {
            MemberAt At = MemberAt::None;
            float OwnYd = -1.0f;
            uint32 WayMs = 0;
            Position Step;              // the point of its own way it walks to next
            uint32 PullerMs = 0;        // its way to the puller was looked at then; it walks to PullerStep while ToPuller
            bool ToPuller = false;
            bool ClosesUp = false;      // it stands on its way back to the stand until the healer, or the healer's members, closed up
            uint32 ShortMs = 0;         // its own way to the point behind the puller was looked at then: ShortYd long (negative: it takes the trail)
            float ShortYd = -1.0f;
            Position ShortStep;
            bool Ahead = false;         // it goes to the place of a stand at the puller by its own way (`BotPullChainOrders::AheadToStand`)
            uint32 AheadMs = 0;         // that way was looked at then: AheadYd long, to AheadStep next
            float AheadYd = -1.0f;
            Position AheadStep;
            Position PullerStep;
            uint32 CasterMs = 0;        // the caster it stays near was looked for then (`BotPullChainOrders::ToCaster`); it walks to CasterStep
            ObjectGuid Caster;
            Position CasterStep;
        };
        std::map<ObjectGuid, MemberWay> MemberWait;   // bot-state: owner State
        std::set<uint32> ChainsDone;   // bot-state: owner State
        /// Walks to a chain's first creature that ran out of time with nothing drawn (`BotPullApproach::WalksAgain`).
        std::map<uint32, uint32> ChainWalks;   // bot-state: owner State
        std::set<ObjectGuid> ChainSkipped;   // bot-state: owner State
        /// The chain's creatures in the gather's order (`bot_dungeon_pull_chain.ordinal`): the tank walks to the first of
        /// them not fighting the party yet; a creature of the committed pack outside the chain comes after them, nearest first.
        std::vector<ObjectGuid> ChainOrder;   // bot-state: owner State
        /// The gather's stand (`BotDungeonMgr::ChainStandOf`): its kind and its spot, if it has one.
        BotPullChain::StandKind StandKind = BotPullChain::StandKind::None;
        Position StandPos;
        /// \a StandPos is the place of a `Tank` stand (`Stand::Placed`), which the puller goes to once its last pack is drawn.
        bool TankPlace = false;
        /// The stand is the place the guide marks for a pack carried to a boss: the damage dealers wait there while the puller fetches it.
        bool CarryPlace = false;
        /// The stand of the gather was a `Tank` one and is a `Party` one at a clear place now (`BotPullApproachOrders::LeaveDrawPlace`).
        bool StandMoved = false;
        /// Where the gather is fought, chosen before it starts off the walk of every patrol outside it (`BotPatrolOrders::PlaceOf`): the
        /// `Party` stand, else the place of its last pack with a clear place. Of \a ChainId's gather only; 0 when no patrol leaves a place clear.
        Position FightPos;
        uint32 FightChain = 0;
        /// Where the puller leads the fight off a patrol's walk, and when it last meant to (`BotPullApproachOrders::PatrolStep`): the
        /// members' wait point meanwhile, since the one beside the puller may lie on that walk.
        Position PatrolSpot;
        uint32 PatrolSpotMs = 0;
        /// A `Party` stand's tags: the creatures the tagger draws (in the guide's order) and the tagger.
        std::vector<ObjectGuid> Tags;   // bot-state: owner State
        ObjectGuid Tagger;
        ObjectGuid TagTarget;
        uint32 TagSinceMs = 0;
        /// The tagger cast its threat redirect on the tank for this chain (`BotPullChainOrders::RedirectToTank`).
        bool TagRedirected = false;
        /// Tag creatures the tagger hands back to the puller (it is attacked before it reached them): the puller's legs.
        std::vector<ObjectGuid> TagsHandback;   // bot-state: owner State
        /// The stand's start (`BotPullApproachOrders::Collapse`, `getMSTime`; 0: not reached since the chain began): the lust
        /// lane's keystone lust qualifies there when the chain holds a `lust` route pull, and the rotation gate `stand_ms`
        /// counts from it.
        uint32 StandAtMs = 0;
        /// The gather ring's last refused cast (`GatherRing`); the next try waits `RingRetryMs` after it.
        uint32 RingFailedMs = 0;
        uint32 RingRetryMs = 0;
        /// The same for the ground strike on the stand (`StandArea`).
        uint32 AreaFailedMs = 0;
        uint32 AreaRetryMs = 0;
    };
}

#endif // TRINITYCORE_BOT_PULL_CHAIN_H
