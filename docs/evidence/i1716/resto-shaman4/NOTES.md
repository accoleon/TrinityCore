Restoration Shaman round 4 on raid finder Nek'zali (3470), slice i1716rs4, against YrXcwT3CxzbGtPQg#1 (Shaman-Restoration actor 10, 137.8 k/s raw, 47.0 k/s effective). Rosters remeasure6 p.stage / q.stage, fresh suffixes per wave; Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1, Bot.Debug.SpellHits = 1 from wave 2 (talent events). Before = round 3 final (enc 9/10 raw 0.74 / 0.76).

| wave | build | enc | bot | kill s | deaths | raw k/s | raw ratio | eff ratio |
|---|---|---|---|---|---|---|---|---|
| 1 | c8d1fe34c7 | 1 | Hahorxqd | 151.1 | 0 | 146.7 | 1.06 | - |
| 1 | c8d1fe34c7 | 2 | Hahorxpc | 138.5 | 0 | 132.4 | 0.96 | - |
| 2 (Tidal Waves on Riptide only, NS block first; Living Stream read a constant +100%) | 64cabce938 | 3 | Hahorxpe | 145.8 | 0 | 165.2 | 1.20 | 2.02 |
| 2 | 64cabce938 | 4 | Hahorxqf | 143.2 | 0 | 146.0 | 1.06 | 1.76 |
| final (Living Stream on the totem countdown) | final | 5 | Hahorxpg | 148.2 | 0 | 183.9 | 1.33 | 2.64 |
| final | final | 6 | Hahorxqh | 139.4 | 0 | 119.8 | 0.87 | 1.51 |

Files: <wave>-ours.txt (casts per minute against the reference, heal rows), <wave>-talents.txt (talent proof rows, auras, `Combat proc talent` event counts), <wave>-ns.txt, <wave>-enc<N>-telemetry.txt (telemetry encounter --ref --players), final-enc<N>-telemetry.json, <wave>-enc<N>-rawheal.json, healers-raw-final.txt, final.check (+ output).

Talents taken by the staged build (both rosters carry the reference player's string) and implemented: Undercurrent 382194 (2 ranks, 1.0% per active Riptide via the Mastery: Deep Healing 77226 healing-done hook), Resurgence 16196 (1 / 0.6 / 0.25% of maximum mana on a Healing Wave / Riptide / Chain Heal critical; the tooltip's variables are not in the client tables), Primal Tide Core 382045, Mana Spring 381930, Living Stream 382482 (Healing Stream and Stormstream Totem), Coalescing Water 470076 (+ spell_proc row for 470077), Tidewaters 462424 (on Surging Totem), Torrent 200072 effect 1, Deluge 200076's Healing Rain half (200075 at each rain pulse), Amplification Core 445029 and Totemic Rebound 445025 for Restoration, Wind Barrier 445031, Spirit Link Totem 98008 (creature_template_spell 98007/98017 + spell_sha_spirit_link), Tidal Waves 51564 (keeps 53390's -20%, Riptide only; it procced on every helpful spell).
Not taken by the build, skipped: Healing Tide Totem 108280 (and Primal Catalyst's Healing Tide part), Downpour 462486, Ancestral Awakening 382309, Overflowing Shores 383223, Flow of the Tides 382039, Improved Earthliving Weapon 382315, Whirling Water 453407, Oversurge 445030.
Not changed: Ascendance 114052 (the reference does not cast it in the fight; spell_sha_ascendance_restoration's EFFECT_8 hook does not match the 12.x data, aura 107, and logs at startup).
Skyfury 462854: encounter_aura shows 25 holders for the whole fight in every pull of round 3 and this round; the 1-2 holders were a characters snapshot, not the raid state. No rule change.
Spirit Link Totem: cast once (enc 4), 98007 has no encounter_aura row; the recorder (BotEncounterBook::AuraRowOf) skips passive auras, so its damage reduction is not observable in telemetry.
Mana: the shaman ends every pull at 250000 / 250000 (Encounter pull power event at the end), so Resurgence and Mana Spring change no throughput.
