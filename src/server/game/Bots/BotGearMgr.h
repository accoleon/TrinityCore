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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_GEAR_MGR_H
#define TRINITYCORE_BOT_GEAR_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <vector>

class Item;
class ItemTemplate;
class Player;

namespace ItemBonusMgr { struct ItemBonusGenerationParams; }

/// One Zygor gear ruleset: the stat weights and the usable item types for a
/// class/spec (same spec ids as `bot_rotation_strategies`, `100000 + class` = pre-spec).
struct BotGearRuleset
{
    uint8 Class = 0;
    /// 1 = strength, 2 = agility, 3 = intellect (0 = none declared).
    uint8 PrimaryStat = 0;
    /// Score of an unweighted white stat (armor / DPS when the ruleset has no
    /// explicit weight for them).
    float WhiteScoreWeight = 0.0f;
    /// Zygor stat key -> weight (only the keys the ruleset weights).
    std::map<std::string, float> StatWeights;
    /// Zygor item-type key -> limit. > 0 = the type needs that character level;
    /// < 0 = the type is tolerated until level -limit (and devalued after).
    std::map<std::string, float> ItemTypeLimits;
};

/// One row of `bot_gear_stat_map`: where the runtime reads a Zygor stat key from.
struct BotGearStatSource
{
    std::string Source;     // item_mod / armor / dps / dps_offhand / socket
    uint16 ItemModType = 0; // ITEM_MOD_* for source = item_mod
};

/// One row of `bot_gear_itemtype_map`: Zygor item type key -> core item data.
struct BotGearItemType
{
    uint32 Class = 0;
    uint32 SubClass = 0;
    uint8 InventoryType = 0; // non-zero only for the ambiguous entries
};

/// The reward choice `PickBestQuestReward` settled on and the rule that took it
/// (Zygor's own vocabulary, `Item-Quest.lua`'s `GetQuestRewardIndex`):
/// "upgrade", "future upgrade", "sells for N copper" or "nothing scorable".
/// The pick log prints the reason next to the item.
struct BotRewardPick
{
    int32 Index = -1;   // -1 = no RewardChoiceItem index (none, or a package pick)
    uint32 ItemId = 0;  // the item the turn-in packet must carry (0 = none)
    LootItemType ItemType = LootItemType::Item;
    uint32 PackageId = 0; // non-zero when ItemId comes from the quest's QuestPackage
    uint32 Count = 1;
    std::string Reason;
};

/// What the runtime decided about one item.
struct BotGearVerdict
{
    bool Usable = false;
    float Score = 0.0f;
    uint32 ScoreSpec = 0;
    std::string TypeKey;        // matched Zygor item-type key ("" = none)
    std::string Reason;         // why it is not usable
    uint8 BestSlot = 0xFF;      // best equipment slot, 0xFF = none
    float EquippedScore = 0.0f; // score of what is in that slot now
    bool Upgrade = false;
    /// The item is not usable *yet* but the only thing missing is the bot's
    /// level (the ruleset's minimum level for its type). The sell path must keep
    /// it: it is an upgrade the bot will be able to wear, not surplus.
    bool FutureUpgrade = false;
};

/// The hands decision of a spec that dual wields without Titan's Grip - the best two-hander
/// the bot carries against the best pair of one-handers (main hand + off hand), worn or in the bags.
struct BotHandsPlan
{
    bool Applies = false;           // the spec pairs (CanDualWield && !CanTitanGrip)
    ObjectGuid TwoHand;             // best legal two-hander (empty = none)
    float TwoHandScore = 0.0f;
    ObjectGuid Main;                // best pair: main hand (empty = none)
    ObjectGuid Off;                 // best pair: off hand (empty = none)
    float MainScore = 0.0f;
    float OffScore = 0.0f;
    float PairScore = 0.0f;         // MainScore + OffScore
    bool PreferTwoHand = false;     // the two-hander is the style to wear
    bool WornTwoHand = false;       // a two-hander is in the main hand now
};

/// What the role-aware keep rule found
/// for an item: the LFG role whose set it belongs to, the spec it scored as and
/// that score. `Role == 0` = keep nothing.
struct BotRoleGearKeep
{
    uint8 Role = 0;
    uint32 SpecId = 0;
    float Score = 0.0f;
    /// The item is right for that role's spec but too high level for the bot
    /// *now* (the same `BotGearVerdict::FutureUpgrade`).
    bool Future = false;
};

/// Bot autogearing (M-autogear): score, validate and equip looted upgrades.
///
/// The decision data comes from the ZygorGuidesViewer gear advisor, compiled by
/// tools/gear-compiler into `bot_gear_ruleset` / `bot_gear_stat_weight` /
/// `bot_gear_itemtype_weight` plus the Zygor-key -> core-data maps
/// (`bot_gear_stat_map`, `bot_gear_itemtype_map`), so no addon key is hardcoded
/// here. Scoring and the equip rules follow docs/bot-autogearing.md.
/// One bot's gear-pass bookkeeping, formerly `BotGearMgr`'s guid-keyed maps (`_nextScanMs`,
/// `_roleSets`, `_roleSetDeferred`, `_statMismatchLogged`). Owned by the bot's `BotAI` (`BotAI::GearState`, reached
/// through `BotGearMgr::StateFor`) and touched only by the map-update thread that ticks the bot, so it needs no lock.
/// It dies with the `BotAI` (logout), and `BotGearMgr::StopBot` resets it for a bot stopped while still in the world.
struct BotGearState
{
    /// The set last provisioned for the bot, and at which level:
    /// the conjuring pass runs once per (seat, spec, level) - re-running it every
    /// 5 s scan would re-walk the item store and the bags for nothing. A bot with
    /// nothing to conjure carries the empty value, so a piece it *loses* later is
    /// conjured again at the same level.
    struct RoleSetState
    {
        uint8 Role = 0;
        uint32 Spec = 0;
        uint8 Level = 0;
    };

    /// The scan throttle.
    uint32 NextScanMs = 0;
    RoleSetState RoleSet;
    /// The conjuring pass is waiting for `GearChangeBlocker` to clear, so the
    /// `Items.gear.role_set_deferred` row is written once per wait, not once per scan.
    bool RoleSetDeferred = false;
    /// A specialization the bot's own spec rule has just moved it to (`RequestSpecSet`): the next scan
    /// that is not blocked provisions that spec's whole set once, then clears it. 0 = none.
    uint32 SpecSetPending = 0;
    /// The pending spec set is waiting for `GearChangeBlocker` to clear (one `role_set_deferred` row per wait).
    bool SpecSetDeferred = false;
    /// The (guid, spec) pairs a wrong-main-stat line was logged for, so the gear pass logs it once.
    std::set<std::pair<uint32, uint32>> StatMismatchLogged;

    /// Forget everything (what `BotGearMgr::StopBot` did to the per-bot maps).
    void Reset() { *this = BotGearState{}; }
};

class TC_GAME_API BotGearMgr
{
public:
    static BotGearMgr* instance();

    BotGearMgr(BotGearMgr const&) = delete;
    BotGearMgr(BotGearMgr&&) = delete;
    BotGearMgr& operator=(BotGearMgr const&) = delete;
    BotGearMgr& operator=(BotGearMgr&&) = delete;

    /// Load the `bot_gear*` tables (called once from BotMgr::Initialize).
    void Load();

    bool IsLoaded() const { return _loaded; }

    /// Score \a item for \a specId at the bot's level: sum of stat values x
    /// weights, armour/DPS at the ruleset's weight (else `whiteScoreWeight`),
    /// socket count, all scaled by the armour-type level grace.
    float ScoreItem(Item* item, Player* bot, uint32 specId) const;

    /// Evaluate \a item for \a bot: usability, score and the slot it would fight
    /// for. `ScoreSpec` reports which ruleset was actually used (the rotation
    /// spec, else the class baseline). \a specId overrides that choice - the
    /// role-set pass scores an item for the *role's* spec, not the bot's.
    BotGearVerdict Evaluate(Item* item, Player* bot, uint32 specId = 0) const;

    /// Equip every upgrade currently in the bags (best candidate per slot) for
    /// \a specId (0 = the bot's own gear spec - see `Evaluate`).
    /// @return the number of items equipped.
    uint32 TryEquipUpgrades(Player* bot, uint32 specId = 0);

    /// Whether the sell path must keep \a item because another role the bot's
    /// class can be assigned by the finder would wear it (the keep side): a Fury warrior's ruleset has no SHIELD row, so the
    /// advisor calls a shield "not usable by this class/spec" and the
    /// sell path would sell exactly the gear the tank seat needs. The answer is bounded by
    /// the class's own role specs (`GetRoleSpec` -> at most tank/heal/dps), never
    /// by "anything the class could ever wear".
    ///
    /// Retention is per role, not per spec: a class's several
    /// same-role specializations (a mage's three damage specs) contribute one set
    /// between them, while every *different* role does - a Fury warrior keeps a
    /// one-hander and a shield for the Protection seat alongside its
    /// two-handers, and the role's verdict ignores a worn piece that role could
    /// not equip at all.
    BotRoleGearKeep KeepForRole(Item* item, Player* bot) const;

    /// Whether the sell path must keep the weapon / off hand
    /// \a item for \a specId, the specialization a seated bot goes back to: it is
    /// an upgrade or future upgrade under that spec, or the best piece the bot
    /// carries for its slot under that spec (the one it wielded before the seat).
    bool KeepsForSpec(Item* item, Player* bot, uint32 specId) const;

    /// Give \a bot the gear its \a lfgRole set needs (the
    /// provision side): resolve the role to a spec, pick the best scored piece
    /// per slot out of the item store with the compiled role spec's own weights
    /// (`ScoreItem`), put them in the bags and hand the swap to
    /// `TryEquipUpgrades` - the effect happens, the mundane cause (buying or
    /// looting the set) is skipped.
    ///
    /// Guarded so real loot is never churned: an item the bot already carries is
    /// never conjured, and a generated piece never replaces a worn piece of
    /// an equal-or-higher item level that the role could wear. Idempotent - a bot
    /// already holding the set gets nothing.
    /// @return the number of items equipped.
    uint32 ProvisionRoleSet(Player* bot, uint8 lfgRole);

    /// The GM command's provisioning: the whole set for \a bot's own spec (\a lfgRole 0) or for the spec
    /// `BotRotationMgr::GetRoleSpec` resolves for \a lfgRole. With \a dropParams, every piece is generated as
    /// a drop of that context (and keystone level) would be: the pool is the items whose bonus tree gives them an
    /// upgrade-track bonus list for it, no PvP item, and each piece carries those bonus lists. Without, the
    /// configured `Bot.AutoGear.RoleSets.MaxQuality` level-band pool. Refused with \a error set when a
    /// `GearChangeBlocker` holds.
    /// @return the number of items equipped.
    uint32 ProvisionOnCommand(Player* bot, uint8 lfgRole, ItemBonusMgr::ItemBonusGenerationParams const* dropParams,
        std::string& error);

    /// Provisions \a specId for \a lfgRole again as dungeon drops, Heroic context first, then Mythic, until the
    /// bot's average item level reaches \a required; the first context that does stands. \a context names the
    /// last context applied ("none" when no pass ran; the caller seeds it). \a error is set when a pass is refused
    /// (`GearChangeBlocker`).
    /// @return the bot's average item level after the passes.
    float TopUpToItemLevel(Player* bot, uint32 specId, uint8 lfgRole, uint16 required, std::string_view& context,
        std::string& error);

    /// The weapon slots \a bot's \a specId has to fill and cannot: the main hand
    /// when the ruleset carries any weapon type and the hand is empty or holds a
    /// type the spec cannot use, and the off hand *only* for a spec whose ruleset
    /// carries a SHIELD. A dual-wield or Titan's-Grip off hand
    /// is a choice, never a requirement, so a Fury warrior holding its
    /// two-hander reports nothing. Empty = the bot is armed for its spec.
    std::vector<uint8> MissingWeaponSlots(Player* bot, uint32 specId) const;

    /// Whether the weapon \a proto may sit in \a slot for \a specId (GetCandidateSlots); a non-weapon always may.
    bool FitsWeaponSlot(ItemTemplate const* proto, Player* bot, uint32 specId, uint8 slot) const;

    /// Whether \a item, equipped in \a slot, carries a single main
    /// stat (strength, agility or intellect) that is not \a specId's, so the slot
    /// counts as missing. A hybrid main-stat item and one with no main stat are
    /// not. Logs one line per (bot, item, spec).
    bool WeaponMainStatMismatch(Player* bot, Item* item, uint8 slot, uint32 specId) const;

    /// Ask for \a specId's whole set at \a bot's next unblocked scan (a spec change made outside a seat,
    /// such as a solo bot leaving a healer spec: the unseated pass only conjures missing weapon slots, so the
    /// armour would keep the old spec's main stat). Called on the thread that ticks \a bot.
    void RequestSpecSet(Player* bot, uint32 specId);

    /// Throttled bag scan, ticked from BotAI next to the rotation (covers login
    /// and level-ups as well as fresh loot).
    void UpdateBot(Player* bot, uint32 diff);

    /// Why \a bot cannot change its gear right now ("combat", "stunned", "charmed",
    /// "casting", "channeling"), or nullptr when it can. These are the states in which
    /// `Player::CanEquipItem` refuses armour (combat) or every piece (a cast, a stun, a charm), so a
    /// role-set pass run in one of them conjures a set the swap cannot put on.
    static char const* GearChangeBlocker(Player* bot);

    /// Drop per-bot state (called from BotMgr::LogoutBot): resets the bot's `BotGearState` when it is still in the world.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid - none (the per-bot state lives
    /// on the `BotAI`); \a kept receives the kept-tagged ones (none).
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// \a bot's gear state on its `BotAI`, or null when it has none.
    static BotGearState* FindState(Player const* bot);
    /// `FindState`, or a per-thread scratch state reset on every call when there is none, so a caller without a
    /// `BotAI` gets the answers of a bot that has just logged in.
    static BotGearState& StateFor(Player const* bot);

    /// Whether \a specId dual wields without Titan's Grip: the hands are planned as a two-hander against
    /// a pair of one-handers (`PlanHands`).
    bool UsesHandPairing(Player* bot, uint32 specId) const;

    /// The best two-hander against the best one-hand pair among the worn weapons and the bag
    /// items of quality >= \a minQuality that pass `Evaluate`'s gates. Plain score sum, no hand weighting;
    /// a tie keeps the worn style. `Applies` is false for a spec that does not pair.
    /// \a extra is an item the bot does not carry yet (the role-set probe, a quest reward) weighed as if it
    /// were in the bags, so a generated one-hander is planned against the worn two-hander.
    BotHandsPlan PlanHands(Player* bot, uint32 specId, uint8 minQuality, Item* extra = nullptr) const;

    /// The `.bots gear` "hands plan:" line, "" when the spec does not pair.
    std::string DescribeHands(Player* bot) const;

    /// One human-readable line about \a item, for `.bots gear`.
    std::string DescribeItem(Item* item, Player* bot) const;

    /// The gear ruleset spec for a bot: its rotation spec, else the class
    /// baseline, else 0.
    uint32 GetGearSpec(Player* bot) const;

    /// Whether \a bot may put a second one-hander in the off hand.
    bool CanDualWield(Player* bot, uint32 specId) const;

    /// The reward choice of \a quest to send, and the rule that took it - Zygor's
    /// `QuestItem:GetQuestRewardIndex` applied by the bot instead of a human:
    /// the **upgrade** with the biggest score change first (also a
    /// `BotGearVerdict::FutureUpgrade` - the bot will wear it),
    /// else the choice worth the most **money** at a vendor
    /// (`Item::GetSellPrice(bot, true) * RewardChoiceItemCount`, the same number
    /// `BotLootMgr::SellSurplus` credits), else the first item choice. A
    /// socket-less bot never sees the reward list, so without this the turn-in
    /// would always take the *first* item - a cloth glove over the bot's own
    /// armour type. `Index` is -1 when there is nothing to pick between (no
    /// choice items, no advisor data, nothing scorable).
    BotRewardPick PickBestQuestReward(Player* bot, uint32 questId) const;

    /// Whether \a bot may put a second *two*-hander in the off hand: the core's Titan's
    /// Grip, a Fury warrior from level 14 (the addon's rule - the core's
    /// `CanTitanGrip` flag is talent-driven and bots never pick talents).
    bool CanTitanGrip(Player* bot, uint32 specId) const;

private:
    BotGearMgr() = default;
    ~BotGearMgr() = default;

    /// The Zygor type key of \a proto ("" = the type is not mapped at all).
    std::string GetTypeKey(ItemTemplate const* proto) const;

    /// Equipment slot for \a proto as the bot would use it, or 0xFF. For rings
    /// and trinkets this picks the weaker of the two slots.
    uint8 GetTargetSlot(Item* item, Player* bot, uint32 specId) const;

    /// The equipment slots \a proto may take for \a bot, in preference order;
    /// NULL_SLOT in the second entry when there is only one. Mirrors the addon's
    /// `get_slots_by_type` + `GetValidSlots`, including the weapon rules the
    /// class/spec changes (dual wield, Titan's Grip, the rogue-subtlety and
    /// enhancement-shaman off-hand-only weapons, thrown in the off hand).
    /// \a ignoreWornTwoHand offers a one-hander the off hand although a two-hander is worn (the hands
    /// plan decides the style, then this stays the one place that holds the per-spec hand rules).
    std::array<uint8, 2> GetCandidateSlots(ItemTemplate const* proto, Player* bot, uint32 specId,
        bool ignoreWornTwoHand = false) const;

    /// Evaluate's gate block (not equippable ... unique carried): true when \a item may be worn by the
    /// spec in \a verdict.ScoreSpec; otherwise fills Reason / FutureUpgrade. Sets TypeKey.
    bool PassesGates(Item* item, Player* bot, BotGearVerdict& verdict) const;

    /// The move sequence that wears \a item (from the bags) in \a slot; true when it was equipped.
    /// \a replacedOut is set when an item went back to the bags.
    bool EquipIntoSlot(Player* bot, Item* item, uint8 slot, uint32 scoreSpec, std::string const& typeKey,
        float score, float replacedScore, bool& replacedOut);

    /// The shared provisioning body: the set for \a specId. \a slots empty
    /// conjures the whole set (a seat); otherwise only picks
    /// whose *equip* candidates include one of \a slots (a spec that cannot fill
    /// a weapon slot). \a lfgRole is the seat for the log line,
    /// 0 when the bot's own spec is the reason. \a dropParams, when set, generates each piece as a drop of
    /// that item context (`ProvisionOnCommand`).
    uint32 ProvisionSpecSet(Player* bot, uint32 specId, uint8 lfgRole, std::vector<uint8> const& slots,
        ItemBonusMgr::ItemBonusGenerationParams const* dropParams = nullptr);

    /// Whether \a proto's Zygor type key is one the \a specId ruleset can wear
    /// at the bot's level (the same two gates `Evaluate` applies first).
    bool IsRoleLegal(ItemTemplate const* proto, uint32 specId, uint8 level) const;

    std::map<uint32, BotGearRuleset> _rulesets;
    /// ITEM_MOD_* -> Zygor stat key (from bot_gear_stat_map).
    std::map<uint16, std::string> _statKeysByMod;
    /// Keys whose source is not an item stat (armor / dps / socket).
    std::map<std::string, BotGearStatSource> _statSources;
    std::map<std::string, BotGearItemType> _itemTypes;
    /// (class << 16 | subclass) -> item type key.
    std::map<uint32, std::string> _typeKeyByClassSubclass;
    // The per-bot scan throttle, role set, deferral flag and stat-mismatch log moved to `BotGearState`.
    bool _loaded = false;
};

#define sBotGearMgr BotGearMgr::instance()

#endif // TRINITYCORE_BOT_GEAR_MGR_H
