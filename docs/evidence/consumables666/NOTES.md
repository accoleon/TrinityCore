# Item 666 run 2 - consumables engine on current bots

## Engine (slice/slice-consum666b)
- `BotConsumables.{h,cpp}` (from run 1 9a1c216798 + 040b604a26): categories, classifier, `Use()` with
  `consumable used:` (hp/mana read before the cast) and the 30 s rate-limited `consumable none:`.
- DSL: `ActionKind::UseItem` (ladder only), `rest [mana] <pct>` (target blocks), gates `self_mana_pct`,
  `eating`, `drinking` (aura of the last `use_item food|drink` spell, `BotQuestMgr::IsEating/IsDrinking`).
- `BotTargetMgr::Decide` Rest: mana pct when `RestMana` (rule skipped without a mana pool), health otherwise;
  `BotTargetDecision::RestMana`.
- `BotQuestMgr::RestInPlace(bot, state, pct, mana)`: RestHeldHealth/RestHeldMana, RestStartMana, DiagStep names
  the resource; `CheckRestEnd` appends `, mana a% -> b%, held for health|mana|both, consumed food|drink|both|-`
  and ends a mana window with `mana reached the line`. The casting branch of `UpdateBot` keeps a mana rest fresh
  against mana (it compared health only).
- `.bots give` RBAC 1027; auto-sell keeps consumables. No `Bot.*` key, no engine-side mana hold.

## Staging
- Mana bots >= 15 in the template: Alex (warlock 17) is step-stopped on quest 26257 (objective creature 42601 has
  no spawn; `bot_stopped` row objective_no_credit). Paul (mage 11 -> `.character level` 15) and Maddox
  (priest 9 -> 15) used instead; Gerrick (warrior 8 -> 15) for the food row. Bots kept online with `.bots mode <b> staged`.
- In-combat rows by `.bots summon Paul 117 5 2` + `.bots set` (mana 210 = 15 %, hp 30, hp 20).
- Food row: Gerrick hp 30 -> `recuperate cast`, +10 s, hp 40 -> `consumable used: food`, next `rest ended ... (line 95%) ... consumed food`.

## Not staged: the mana rest (rows 2-3)
Paul (3 attempts) and Maddox (3 attempts) at mana 30 % after a kill: the target layer was in situation
`travelling`, block `avoid_unless_caught`, whose rules are
`when not in_combat and (self_mana_pct < 60 or drinking) and any(objectives, distance <= 30) -> rest mana 95`;
no objective within 30 yd, so the rule never matches (bots-events: `travelling|yield` with no rest verb). The
ladder's `use_item drink` rung still fired at a standstill (4 drinks, `in combat 0`), and the bot walked off and
broke the drink aura (Paul drank 1645 at 47 %, 159 at 53 %, 1645 again at 57 %): with no rest to hold it, a drink
in `travelling` is wasted. The same block holds no health rest either (Maddox yielded at hp 12.9 %).
