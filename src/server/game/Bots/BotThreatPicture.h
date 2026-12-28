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

#ifndef TRINITYCORE_BOT_THREAT_PICTURE_H
#define TRINITYCORE_BOT_THREAT_PICTURE_H

#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

/// One party's fight as the unit plates show it to a player: every creature that fights a member, whom it attacks, the threat of each member and how
/// far the next cast of a member may go before the creature turns on it. Plain values and rules; `BotThreatPictures` fills and reads it.
namespace BotThreatPicture
{
    /// The share of its victim's threat another member needs to draw a creature (`ThreatManager::ReselectVictim`): in the creature's melee reach, and beyond it.
    inline constexpr float TURN_MELEE = 1.1f;
    inline constexpr float TURN_RANGED = 1.3f;
    /// What of the tank's threat a second so far is counted on until a cast lands.
    inline constexpr float TANK_GOES_ON = 0.5f;
    /// A creature looks once a second whom it attacks (`ThreatManager::THREAT_UPDATE_INTERVAL`): so long after a strike lands on average.
    inline constexpr float LOOKS_SEC = 0.5f;
    /// A creature that dies within this after a cast lands turns on nobody in time.
    inline constexpr float DIES_SEC = 1.5f;
    /// Blows that take less than this share of a member's health together are borne.
    inline constexpr float LIGHT_SHARE = 0.05f;
    /// The blows of a priority target a member takes until the tank has it, and the share of its health they may take together.
    inline constexpr float PRIORITY_BLOWS = 2.0f;
    inline constexpr float PRIORITY_SHARE = 0.6f;
    /// A blow that takes this share of a member's health kills it as a critical strike.
    inline constexpr float DEADLY_SHARE = 0.5f;
    /// How seldom a cast may turn a creature whose blow kills. A death costs the key the seconds of its penalty and the member's damage until it stands again,
    /// some twenty times what one held cast does.
    inline constexpr float DEADLY_CHANCE = 0.05f;
    /// A cast that strikes so many creatures is not held for one of them.
    inline constexpr uint32 AREA_COUNT = 5;
    /// A creature on which the tank wins no threat for this long is not left to it any more. The picture shows the tank's threat, not whether the tank comes.
    inline constexpr uint32 TANK_IDLE_MS = 6000;

    struct Foe
    {
        ObjectGuid Guid;
        ObjectGuid Victim;
        uint32 Entry = 0;
        float VictimThreat = 0.0f;
        float TankThreat = 0.0f;        // the highest of the party's tanks
        float TankPerSec = 0.0f;        // what the tank adds a second
        float Health = 0.0f;
        float LossPerSec = 0.0f;        // the health it loses a second
        uint32 HeldMs = 0;              // under a stun, fear or incapacitate for so long
        uint32 TauntMs = 0;             // a tank's taunt lasts so long
        bool OnTank = false;
        bool OnMember = false;          // it attacks a member that is no tank ...
        bool Strikes = false;           // ... and has it in reach
        bool Fixed = false;             // a fixate, not threat, names its victim
        bool Harmless = false;          // it neither walks nor strikes, or is a kill-first creature that never swings
        bool Priority = false;          // the party kills it first
        bool TankStruck = false;        // a strike of the tank has landed on it since it joined
        // Kept from one picture to the next.
        uint32 TankGainMs = 0;          // when the tank last won threat on it
        uint32 LeftMs = 0;              // since when a member leaves it to the tank (0: none does)
        float Wanted = 0.0f;            // the threat members would have added and kept back
        uint32 WantedMs = 0;
    };

    struct Member
    {
        ObjectGuid Guid;
        bool Tank = false;
        float Light = 0.0f;             // the threat of a swing with what it sets off ...
        float LightMost = 0.0f;         // ... and what one adds at the most
        ObjectGuid Refused;             // the creature its last cast was kept off ...
        uint32 RefusedSpell = 0;        // ... that cast
        uint32 RefusedMs = 0;
        uint32 RowMs = 0;               // when its last refusal was written
        ObjectGuid Struck;              // the target of its last cast ...
        uint32 StruckSpell = 0;
        uint32 StruckMs = 0;
        float StruckAdds = 0.0f;        // ... and what that was expected to add there ...
        float StruckMost = 0.0f;        // ... at the most
        float StruckBeside = 0.0f;      // ... and on another creature it reaches
    };

    struct Picture
    {
        std::vector<Member> Members;
        std::vector<Foe> Foes;
        std::vector<float> Threats;     // of each member on each foe, `Foes` by `Members`
        std::vector<ObjectGuid> Struck; // what the tank's strikes landed on since the picture was built
        uint32 BuiltMs = 0;

        Foe* FindFoe(ObjectGuid guid)
        {
            auto const at = std::ranges::find(Foes, guid, &Foe::Guid);
            return at == Foes.end() ? nullptr : &*at;
        }
        Member* FindMember(ObjectGuid guid)
        {
            auto const at = std::ranges::find(Members, guid, &Member::Guid);
            return at == Members.end() ? nullptr : &*at;
        }
        float ThreatOf(Foe const& foe, Member const& member) const
        {
            return Threats[std::size_t(&foe - Foes.data()) * Members.size() + std::size_t(&member - Members.data())];
        }
    };

    /// What a member's last cast still adds to its threat on \a foe: the picture built at \a builtMs shows it once the cast has landed.
    inline float InFlight(Member const& member, ObjectGuid foe, uint32 builtMs)
    {
        return member.StruckMs && member.Struck == foe && int32(member.StruckMs - builtMs) > 0 ? member.StruckAdds : 0.0f;
    }

    /// One strike of a member on one creature.
    struct Strike
    {
        float Mine = 0.0f;              // the member's threat there now
        float Adds = 0.0f;              // what the strike adds
        float LandSec = 0.0f;
        bool Melee = false;             // the member stands in the creature's reach
        bool Own = false;               // the creature attacks the member already
        uint32 LeftMs = 0;              // how long the creature has been left to the tank, from its last threat on
    };

    /// How much threat the member may still add before the creature turns on it: what the tank adds until the creature looks again counts.
    inline float Room(Foe const& foe, Strike const& strike)
    {
        float const until = std::max(strike.LandSec + LOOKS_SEC, float(foe.TauntMs) / 1000.0f);
        float const held = foe.VictimThreat + (foe.OnTank ? foe.TankPerSec * TANK_GOES_ON * until : 0.0f);
        return held * (strike.Melee ? TURN_MELEE : TURN_RANGED) - strike.Mine;
    }

    enum class Verdict : uint8 { Own, Harmless, Fixed, Held, Relieves, Dies, Room, Idle, Turns };

    constexpr char const* Name(Verdict verdict)
    {
        switch (verdict)
        {
            case Verdict::Own: return "own";
            case Verdict::Harmless: return "harmless";
            case Verdict::Fixed: return "fixed";
            case Verdict::Held: return "held";
            case Verdict::Relieves: return "relieves";
            case Verdict::Dies: return "dies";
            case Verdict::Room: return "room";
            case Verdict::Idle: return "tank_idle";
            case Verdict::Turns: return "turns";
        }
        return "";
    }

    /// What a strike does to whom the creature attacks. All but `Turns` go ahead: the creature is the member's already, cannot answer, is dead or still held
    /// when it would, swings at another member (which the strike relieves), or its victim stays ahead.
    inline Verdict Judge(Foe const& foe, Strike const& strike)
    {
        if (strike.Own)
            return Verdict::Own;
        if (foe.Harmless)
            return Verdict::Harmless;
        if (foe.Fixed)
            return Verdict::Fixed;
        if (float(foe.HeldMs) / 1000.0f > strike.LandSec + DIES_SEC)
            return Verdict::Held;
        if (foe.OnMember && foe.Strikes)
            return Verdict::Relieves;
        if (foe.Health <= strike.Adds + foe.LossPerSec * (strike.LandSec + DIES_SEC))
            return Verdict::Dies;
        if (strike.Adds < Room(foe, strike))
            return Verdict::Room;
        return strike.LeftMs >= TANK_IDLE_MS ? Verdict::Idle : Verdict::Turns;
    }

    /// Whether a cast that turns creatures goes ahead: their blows are borne (\a blowShare of the member's health, one of each), or the only one is a priority
    /// target the member outlives until the tank has it.
    constexpr bool Bears(float blowShare, uint32 turned, bool priority)
    {
        return blowShare < LIGHT_SHARE || (priority && turned == 1 && blowShare * PRIORITY_BLOWS <= PRIORITY_SHARE);
    }

    /// Whether a cast on \a struck creatures goes ahead although one of them turns: the tank takes it back at once (\a taunt: it stands ready), and the blow
    /// until then does not kill as a critical strike either.
    constexpr bool TakenBack(float blowShare, uint32 turned, std::size_t struck, bool taunt)
    {
        return taunt && turned == 1 && struck >= AREA_COUNT && blowShare < DEADLY_SHARE;
    }

    /// Of two creatures the tank does not hold firmly the one it strikes first: a priority target, then the one more damage waits for, then the nearer.
    struct Claim
    {
        bool Priority = false;
        float Wanted = 0.0f;
        float TankYd = 0.0f;
    };
    constexpr bool StrikesFirst(Claim const& a, Claim const& b)
    {
        if (a.Priority != b.Priority)
            return a.Priority;
        if (a.Wanted != b.Wanted)
            return a.Wanted > b.Wanted;
        return a.TankYd < b.TankYd;
    }

    /// The average of what a cast does and how far it strays, the last ones weighing most, and how the amounts of the last ones are spread.
    struct Learned
    {
        static constexpr std::size_t BANDS = 48;
        static constexpr float PER_OCTAVE = 3.0f;       // bands from an amount to its double
        static constexpr float LOWEST = 1.0f / 64.0f;   // the first band ends one step above it
        /// After so many casts the earlier ones weigh half: a proc that comes with one cast in dozens is in them.
        static constexpr uint32 BLOCK = 200;

        float Mean = 0.0f;
        float Stray = 0.0f;
        uint32 Count = 0;
        float Weight = 0.0f;                            // of all bands
        std::array<float, BANDS> Bands{};

        void Note(float amount)
        {
            float const weight = std::max(1.0f / float(++Count), 0.1f);
            float const off = amount - Mean;
            Mean += off * weight;
            Stray += (std::abs(off) - Stray) * weight;
            if (Count % BLOCK == 0)
            {
                Weight *= 0.5f;
                for (float& band : Bands)
                    band *= 0.5f;
            }
            float const at = amount > LOWEST ? std::log2(amount / LOWEST) * PER_OCTAVE : 0.0f;
            Bands[std::min(std::size_t(at), BANDS - 1)] += 1.0f;
            Weight += 1.0f;
        }
        /// What the next one is counted as: a proc that comes with every other cast is in it.
        float Next() const { return Mean + Stray; }
        /// The amount that only the share \a chance of the casts exceeds.
        float Within(float chance) const
        {
            float left = chance * Weight;
            for (std::size_t band = BANDS; band-- > 0; left -= Bands[band])
                if (Bands[band] > left)
                    return LOWEST * std::exp2((float(band + 1) - left / Bands[band]) / PER_OCTAVE);
            return 0.0f;
        }
        /// What it may do where being wrong once kills.
        float Most() const { return std::max(Next(), Within(DEADLY_CHANCE)); }
    };
}

#endif
