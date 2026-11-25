# Item 1217: Retribution Crusade 1253598 haste on Avenging Wrath effect 10
- Fix: spell_pal_avenging_wrath_crusade_haste (31884, 454351) sets effect 10 (aura 193) to 0 without Crusade, Crusade effect 0
  with it, and keeps the accumulated amount when the active aura is re-applied (Aura::SetStackAmount recalculates every effect);
  spell_pal_crusade_haste (1253598) adds Crusade effect 0 per Holy Power spent (a free spender 3), capped at Crusade effect 1.
- Bots (bots.sh): create.sh, then `character level`, `bots spec <bot> 70`; `bots knows <bot> 1253598` read 1 for Qcrusa/b/c (90),
  Qnoca/b (80), Qnoce (70) and 0 for Qnocc (40), Qnocd (55), all with HasSpell(31884) = 1.
- Run: rounds.sh 8 (a summoned Frenzied Berserker 248684 per bot per round, the bots' own rotation).
- acceptance.check passes on this boot (9/9). Every Crusade bot has Radiant Glory, so its wings are 454351; 31884 appears only
  on the bots without Crusade. No `re-applied` line: Radiant Glory's 454351 never re-triggered while active in this run.
- Review re-run on 3aa81460de (rounds.sh 4): 42 `spent 0 (free, Light's Deliverance)` lines on 427453, every one with the haste
  effect unchanged; 48 paid Hammer of Light and 142 paid Final Verdict lines (spent 3); 0 `spent 3 (free)` lines. The bots'
  Divine Purpose is 408459 (`bots knows` = 1; 223817 = 0), which has no spell_script_names row, so Divine Purpose 223819 is
  never applied and no free spender other than Light's Deliverance occurs. acceptance.check (free-spender split) passes 13/13.
