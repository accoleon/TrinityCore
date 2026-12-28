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

#include "MythicPlusPackets.h"
#include "PacketOperators.h"

namespace WorldPackets::MythicPlus
{
WorldPacket const* MythicPlusSeasonData::Write()
{
    _worldPacket << Bits<1>(IsMythicPlusActive);
    _worldPacket.FlushBits();

    return &_worldPacket;
}

WorldPacket const* MythicPlusCurrentAffixes::Write()
{
    _worldPacket << Size<uint32>(Affixes);
    for (MythicPlusCurrentAffix const& affix : Affixes)
    {
        _worldPacket << int32(affix.KeystoneAffixID);
        _worldPacket << int32(affix.RequiredSeason);
    }

    return &_worldPacket;
}

void MythicPlusRequestMapStats::Read()
{
    _worldPacket >> BnetAccountGUID;
    _worldPacket >> GuildClubMemberID;
}

static ByteBuffer& operator<<(ByteBuffer& data, MythicPlusReward const& reward)
{
    data << int32(reward.Unknown1);
    data << int32(reward.Unknown2);
    data << int64(reward.Unknown3);
    data << int64(reward.Unknown4);
    data << int64(reward.Unknown5);
    data << Bits<1>(reward.Unknown6);
    data.FlushBits();

    return data;
}

WorldPacket const* MythicPlusAllMapStats::Write()
{
    _worldPacket << Size<uint32>(Runs);
    _worldPacket << Size<uint32>(Rewards);
    _worldPacket << int32(Season);
    _worldPacket << int32(Subseason);
    for (MythicPlusRun const& run : Runs)
        _worldPacket << run;

    for (MythicPlusReward const& reward : Rewards)
        _worldPacket << reward;

    return &_worldPacket;
}

void ChallengeModeRequestLeaders::Read()
{
    _worldPacket >> MapID;
    _worldPacket >> ChallengeID;
    _worldPacket.rfinish();
}

WorldPacket const* ChallengeModeRequestLeadersResult::Write()
{
    _worldPacket << int32(MapID);
    _worldPacket << int32(ChallengeID);
    _worldPacket << LastGuildUpdate;
    _worldPacket << LastRealmUpdate;
    _worldPacket << uint32(0);                                      // GuildLeaders
    _worldPacket << uint32(0);                                      // RealmLeaders

    return &_worldPacket;
}

void StartChallengeMode::Read()
{
    _worldPacket >> Bag;
    _worldPacket >> Slot;
    _worldPacket >> GameObjectGUID;
}

WorldPacket const* ChallengeModeStart::Write()
{
    _worldPacket << int32(MapID);
    _worldPacket << int32(ChallengeID);
    _worldPacket << int32(ChallengeLevel);
    _worldPacket << int32(DeathCount);
    _worldPacket << Size<uint32>(Affixes);
    _worldPacket << uint32(0);                                      // EncounterStartPlayerInfo
    for (int32 affix : Affixes)
        _worldPacket << int32(affix);

    _worldPacket << Bits<1>(WasActiveKeystoneCharged);
    _worldPacket.FlushBits();

    return &_worldPacket;
}

WorldPacket const* ChallengeModeUpdateDeathCount::Write()
{
    _worldPacket << int32(NewDeathCount);

    return &_worldPacket;
}

WorldPacket const* ChallengeModeReset::Write()
{
    _worldPacket << int32(MapID);

    return &_worldPacket;
}

WorldPacket const* ChallengeModeComplete::Write()
{
    _worldPacket << Run;
    _worldPacket << float(NewDungeonScore);
    _worldPacket << Size<uint32>(Members);
    _worldPacket << uint32(0);      // entries of a list between the members and the flags, 10 bytes each when empty
    _worldPacket << uint32(0);      // entries of a second such list
    _worldPacket << int32(0);       // three values the client reads before the members, their meaning is unknown
    _worldPacket << int32(0);
    _worldPacket << int32(0);

    for (ChallengeModeCompletionMember const& member : Members)
    {
        _worldPacket << member.GUID;
        _worldPacket << SizedString::BitsSize<6>(member.Name);
        _worldPacket << Bits<1>(member.IsEligibleForScore);
        _worldPacket.FlushBits();
        _worldPacket << SizedString::Data(member.Name);
    }

    _worldPacket << Bits<1>(IsPracticeRun);
    _worldPacket << Bits<1>(IsMapRecord);
    _worldPacket << Bits<1>(IsAffixRecord);
    _worldPacket.FlushBits();

    return &_worldPacket;
}

WorldPacket const* StartElapsedTimer::Write()
{
    _worldPacket << int64(CurrentDuration);
    _worldPacket << int32(TimerID);

    return &_worldPacket;
}

WorldPacket const* StopElapsedTimer::Write()
{
    _worldPacket << int32(TimerID);
    _worldPacket << Bits<1>(KeepTimer);
    _worldPacket.FlushBits();

    return &_worldPacket;
}
}
