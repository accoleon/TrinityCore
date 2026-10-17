/*
 * Player bots (local/out-of-tree), roadmap item 512: fight recording.
 *
 * A FIGHT is one bot's combat enter -> leave; its COMBATANTS are the hostile units engaged with the
 * bot, each with a join and a leave. Only moments are recorded (start/join/leave/retreat/death/end),
 * each as a light snapshot, and written asynchronously when the fight ends (`bot_fight`,
 * `bot_fight_event`). Gated by `Bot.Daring.Record` (default 1). Nothing here decides anything: item 513
 * learns from these rows.
 */
#ifndef BOT_FIGHT_MGR_H
#define BOT_FIGHT_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class Player;
class Unit;

class TC_GAME_API BotFightMgr
{
public:
    struct Fight;
    static BotFightMgr* instance();

    /// Per bot tick: diff the attacker set; start / join / leave / end. A single bool read when idle.
    void Tick(Player* bot, std::unique_ptr<Fight>& slot);
    /// Called from the bot-death funnel (Unit::Kill): writes a `death` event and closes the fight.
    void OnDeath(Player* bot);
    /// Throttled (10 s) ReloadConfig, called from the world thread's BotMgr::Update.
    void MaybeReloadConfig();
    /// Called when RetreatFromFight starts a retreat.
    void OnRetreat(Player* bot);

    // ---- Item 513: the self-tuning daring learner (per-bot retreat line per pressure bucket) ----
    struct Daring
    {
        float R[6] = { 0, 0, 0, 0, 0, 0 };      // [1..5] retreat line, hp %
        uint32 Wins[6] = { 0, 0, 0, 0, 0, 0 };
        uint32 Deaths[6] = { 0, 0, 0, 0, 0, 0 };
        uint32 Retreats[6] = { 0, 0, 0, 0, 0, 0 };
        bool Loaded = false;
        uint8 LastLevel = 0;
        uint32 LastSpec = 0;
        uint32 LastSpells = 0;
        uint32 NextCheckMs = 0;
    };
    bool DaringEnabled() const { return _daringOn.load(std::memory_order_relaxed); }
    float EngageMargin() const { return _daringMargin.load(std::memory_order_relaxed); }
    static uint8 Bucket(float pressure);
    /// This bot's state (nullptr for a non-bot); loads it from `bot_daring` on first use.
    Daring* DaringOf(Player* bot);
    /// R[bucket] (0 when the learner is off or the bot has no state).
    float Line(Player* bot, uint8 bucket);
    /// The bot's regroup / engage target for bucket b: min(100, R[b] + EngageMargin).
    float RecoverLine(Player* bot, uint8 bucket);
    /// Pressure weight of one creature against this bot (the same weights a fight records).
    float WeightOf(Player* bot, Unit* unit) const;
    /// Pressure of the live attackers on the bot right now.
    float AttackerPressure(Player* bot) const;
    /// Per-tick (throttled inside): level-up / newly learned rotation spell relax every line.
    void DaringTick(Player* bot);
    std::string DescribeDaring(Player* bot);

public:
    struct Combatant
    {
        uint32 Entry = 0;
        uint8 Level = 0;
        uint8 Rank = 0;      // 0 normal, 1 elite, 2 rare
        uint64 MaxHp = 0;
        float Weight = 0.0f;
    };
    struct Event
    {
        uint32 TimeMs = 0;
        uint8 Kind = 0;      // index into the kind enum
        uint8 HpPct = 0;
        int8 PowerType = -1;
        uint8 PowerPct = 0;
        uint32 PowerCur = 0;
        uint32 PowerMax = 0;
        int8 Power2Type = -1;
        uint16 Power2Cur = 0;
        uint16 Power2Max = 0;
        float Pressure = 0.0f;
        std::string Ready;
        std::string OnCd;
        bool HasCombatant = false;
        Combatant C;
        uint8 CHpPct = 0;
        uint8 CLeft = 0;     // 0 killed, 1 fled, 2 evaded, 3 alive
    };
    struct Fight
    {
        uint64 Id = 0;
        uint32 StartMs = 0;
        uint32 LastCombatMs = 0;
        int64 StartedAt = 0;
        uint8 Level = 0;
        uint32 Spec = 0;
        uint32 Map = 0;
        bool Retreated = false;
        float StartLine[6] = { 0, 0, 0, 0, 0, 0 };  // item 513: R[] when the fight started
        bool HasStartLine = false;
        uint32 Kills = 0;
        float Peak = 0.0f;
        std::map<ObjectGuid, Combatant> Current;
        std::vector<Event> Events;
    };

    /// Re-read the Bot.Daring.* keys (load + periodic refresh from BotMgr; Tick never reads config).
    void ReloadConfig();

private:
    void Snapshot(Player* bot, Fight& f, Event& e, uint32 now) const;
    void AddEvent(Player* bot, Fight& f, uint8 kind, uint32 now, ObjectGuid const* who, Unit* unit, uint8 left);
    Combatant Describe(Player* bot, Unit* unit) const;
    float Pressure(Fight const& f) const;
    void SaveDaring(Player* bot, Daring const& d);
    void Learn(Daring& d, uint8 p, uint8 outcome);
    void Relax(Player* bot, Daring& d, char const* why);
    void Finish(Player* bot, std::unique_ptr<Fight>& slot, bool died, uint32 now);

    std::atomic<bool> _record{true};
    std::atomic<float> _gapStep{0.15f}, _eliteMult{2.5f}, _rareMult{1.5f}, _greyWeight{0.25f};
    std::atomic<bool> _daringOn{true};
    std::atomic<float> _daringMargin{30.0f}, _deathStep{10.0f}, _winStep{2.0f}, _retreatStep{1.0f}, _levelStep{5.0f};
    std::atomic<float> _floor{0.0f}, _cap{90.0f};
    std::atomic<uint32> _nextReloadMs{0};
    std::atomic<uint64> _seq{0};
};

#define sBotFightMgr BotFightMgr::instance()

#endif
