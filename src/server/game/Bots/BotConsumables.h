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

#ifndef TRINITYCORE_BOT_CONSUMABLES_H
#define TRINITYCORE_BOT_CONSUMABLES_H

#include "Define.h"
#include <optional>
#include <string>
#include <string_view>

class Item;
class Player;
class Unit;
struct ItemTemplate;

/// The consumable categories the rotation DSL's `use_item <category>` verb
/// names, the classifier that maps a bag item to them (by its on-use spell's effects), the strength rank
/// (vendor loop reuses `Strength`/`Classify` to buy "the best food/drink by level"), and the
/// one-shot use with its fall-through reasons.
namespace BotConsumables
{
    enum class Category : uint8 { Drink = 0, Food, HealPotion, ManaPotion, Healthstone, Flask, DamagePotion, WellFed, AugmentRune, WeaponOil, Count };

    char const* Name(Category category);
    bool ParseCategory(std::string_view text, Category& out);

    /// Bitmask (1 << Category) of the categories an item template serves; 0 = not a consumable of ours.
    uint32 Classify(ItemTemplate const* proto);
    /// The on-use spell of an item template, 0 when none.
    uint32 UseSpell(ItemTemplate const* proto);
    /// Rank key: higher level first, then item level, then entry.
    uint64 Strength(ItemTemplate const* proto);

    enum class UseResult : uint8 { Used, Empty, Cooldown, AuraUp, Failed };

    /// Which carried item of a category `Use` takes: one whose on-use spell is \a Prefer before the others, one whose
    /// spell is \a Avoid after them, the strongest within each. 0 names no spell.
    struct Choice
    {
        uint32 Prefer = 0;
        uint32 Avoid = 0;
    };

    /// Use the strongest usable item of \a category on \a bot (dismounts first), ordered by \a choice. On Used, \a itemEntry and
    /// \a spellId name what was cast. Logs `consumable used` when the cast started, a rate-limited `consumable failed`
    /// with the cast result when it did not (Failed), and a rate-limited `consumable none`. A damage potion waits while
    /// the bot casts or channels (Cooldown): its use would cancel the cast in flight; any use waits while an aura
    /// disables casting except class abilities (Bladestorm). No damage potion is used while another one's buff is up.
    UseResult Use(Player* bot, Category category, bool inCombat, uint32& itemEntry, uint32& spellId, Choice choice = {});

    /// Use the first ready on-use effect of the bot's equipped trinkets (the rotation DSL's `use_trinket`): an
    /// instant on-use spell with no loss-of-control removal (the PvP medallion) and no cast time (a quest drum).
    /// A spell that takes an explicit enemy target is cast at \a victim, and is skipped while \a victim is out of its
    /// range or sight; one that takes an ally is cast at \a ally, or at the bot when \a ally is null or out of reach.
    /// On Used, \a itemEntry and \a spellId name what was cast. Logs `Items.trinket.used` /
    /// `Items.trinket.failed` with the cast result.
    UseResult UseTrinket(Player* bot, Unit* victim, Unit* ally, uint32& itemEntry, uint32& spellId);

    /// An equipped trinket whose use shields every member of a party (Soulcoiler Ritual Vessel 1291894: five barriers, each takes half
    /// of a hit): its spell, when it is ready and its cooldown.
    struct PartyShield
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;
        uint32 RecoveryMs = 0;
    };
    std::optional<PartyShield> PartyShieldTrinket(Player const* bot);

    /// How many usable items of \a category \a bot carries (stack counts summed), walking the
    /// bags as `Use` does but without its cooldown/aura checks. The rotation DSL's `carries(<category>)`.
    /// With \a ready only those without a cooldown running.
    uint32 Count(Player const* bot, Category category, bool ready = false);

    /// Before a pull, out of combat inside an instance: use a carried flask whose aura the bot lacks (one flask
    /// aura at a time, as the game keeps it). Returns true when one was used.
    bool UsePrePullFlask(Player* bot);

    /// Before a pull, out of combat inside an instance: use the first of a carried augment rune, a weapon oil or stone, a
    /// Well Fed dish and a flask whose buff the bot lacks (a rune by its own aura, a dish by any Well Fed aura, one whose
    /// first effect names Become Well Fed 1219179; an oil by an equipped weapon it fits that has no temporary enchant, so a
    /// shaman's imbue stays). Returns true when one was used.
    bool UsePrePullConsumables(Player* bot);

    /// The carried augment rune, weapon oil, Well Fed dish and flask whose buff \a bot lacks (the test `UsePrePullConsumables`
    /// uses), their category names appended to \a names. A dish being eaten counts as missing until its Well Fed lands.
    uint32 PrePullBuffsMissing(Player* bot, std::string& names);

    /// \a bot sits with a food aura (one standing up ends) whose periodic trigger, such as a dish's Become Well Fed
    /// 1219179 after 10 s seated, has not ticked yet: a cast that stands it up loses the buff the seat is for.
    bool EatingBeforeTick(Player const* bot);

    /// A dungeon party member that drinks for mana and carries fewer than \a low usable drinks is stocked up to
    /// \a stack of the strongest vendor-sold drink it can use (a plain vendor item, no extended cost or condition),
    /// paying the vendor price when its money covers it, as a player buys water before a dungeon. Logs
    /// `Items.consumable.supplied`, or `Items.consumable.none` with why=no_vendor_drink. Returns the count added.
    uint32 SupplyDrinks(Player* bot, uint32 low, uint32 stack);

    /// The heal-over-time aura of the Recuperate channel (spell 1231411), read once from that spell's
    /// SPELL_EFFECT_TRIGGER_SPELL; 0 when the spell or the effect is missing.
    uint32 RecuperateHealSpell();
    /// \a bot has Recuperate's heal aura up.
    bool HasRecuperateHeal(Player const* bot);
}

#endif
