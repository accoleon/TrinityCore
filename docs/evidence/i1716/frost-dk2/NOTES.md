Frost Death Knight (Flodim, DeathKnight-Frost 1 of Qd8PDF6ZC7MtLWXG#22, 52.5 k/s) on raid finder Nek'zali (3470). Slice i1716fd.
bots.conf: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1, Bot.Rotation.Debug = 1. Rosters: ../remeasure7/cx.stage and cy.stage
with `stack.sh stage --suffix`, four concurrent raids per wave; each wave's rosters were parked (`bots logout`) before the next build.
Encounter ids: encounters.txt (id, result, length, players, deaths, Frost bot). Kill lines of the last boot: closed-kill-lines-last-boot.txt,
kills.check / kills.check.out (5 passed). Per copy: telemetry `encounter N --ref Qd8PDF6ZC7MtLWXG#22 --players --stage` (.txt/.json),
summary.py (table), idle.py (idle seconds by reason and stage), abil.py (abilities beside the reference).

## Waves
| wave | build | copies (enc) | Frost ratio per copy | median | file |
|---|---|---|---|---|---|
| before | 6dbf910d9f | cx 1, cy 2, cx-s 3, cy-t 4 | 1.01, 0.92, 0.93, 0.85 | 0.92 | before/summary.txt |
| Killing Streak haste fix | 4b8ed9390a | cx-e 17, cy-f 18, cx-g 19, cy-h 20 | 0.82, 0.82, 0.57, 0.64 | 0.73 | after/summary-haste-only.txt |
| + rune energize, Runic Empowerment | bd3355fa19 | cx-i 25, cx-k 27 (1 death), cy-l 28, cy-j 26 (3 deaths) | 0.69, 0.69, 0.79, 0.36 | counted 25/28: 0.74 | runes/summary.txt |
All counted copies 25 players, 0 deaths (encounters.txt); 26 and 27 had deaths and are not counted.

## Idle time (idle.py; Combat.rotation.idle rows, each covering the time to the next rotation row, at most 1 s)
Before: per pull 45-60 s "no_rule_matched" in melee (victim within 6 yd, every rule false: no rune for Obliterate/Howling Blast and
Runic Power under Frost Strike's 35) and 19-29 s out_of_range, 17-23 s of it in the intermission on Echo of Jawae / Restless Amani
(the bot walks 40-80 yd to an Echo of Jawae, e.g. enc 19 88-107 s: 81 yd down to 9 yd while moving). Busy 105-121 s of 165-174 s.
The reference has no such gaps: its cast spacing is 1.0-1.2 s under Time Warp and 1.4-1.7 s after (Warcraft Logs cast events
of 49020/49143/49184/439843), a cast every global cooldown.

Cause of the in-melee waits before the fix: our global cooldown was 0.75 s for most of the pull. Killing Streak 1230916 (effect 0
base 15, aura 192 melee/ranged haste) gave 15% Haste per stack, 45-60% at 3-4 stacks (idle row haste_auras "1230916:45,80353:30",
haste_regen 0.49); its talent text reads ${$1230916s1/10}.1% Haste, 1.5% per stack. The Death Knight global cooldown scales with
the haste regen (aura 417 on 137006 class mask), so the bot cast in 0.75 s bursts and then waited on runes. The same haste sped
rune regeneration and auto attacks (Melee 8.1-9.1 k/s vs the reference 5.7): the earlier 0.90-0.94 rounds rested on it.
After the fix: haste_regen 0.89-0.90 at 3 stacks ("1230916:4.5"), Melee 5.1-7.1 k/s (reference 5.7), Obliterate 29-33 casts in
163-179 s (reference 43 in 192 s): the bot is now rune-starved like retail without retail's rune sources.

Runes: a rune energize (Murderous Efficiency 207062, Breath of Sindragosa's end runes, every Effect 30 misc 5) only wrote the
power value; the rune cost check (Spell.cpp CheckRuneCost, popcount of the rune state) and the next SetRuneCooldown read the rune
state, so the rune was lost. Runic Empowerment 81229 (Frost specialization spell: 1.8% per Runic Power spent to grant a rune) had
no implementation. With both: Obliterate 37 casts per pull (25, 27, 28), still under the reference's 43, and the ratio did not rise.

## Lost by ability, counted copies after both fixes (runes/summary.txt, ours / reference)
Obliterate 37/43 casts, 38.5-40.4 / 54.5 k per cast; Reaper's Mark 3/5 casts, 79-83 / 226 k per cast; Exterminate 2.1-2.5 / 4.8 k/s;
Howling Blast 16-17/23 casts. Per hit (reference damage events): Obliterate 325461 ours 15-18 k vs 23.7 k, 1264084 20-26 k vs 30.8 k,
Frost Strike 22 k vs 25.3 k, Reaper's Mark explosion 106-125 k vs 170 k, Exterminate 441424 28-43 k vs 51 k, 441426 11-18 k vs 25 k.

## Why remeasure 7 read 0.74 and the dk round 0.93-0.94
Same code for Death Knights (no Death Knight change between af111e03bc and 6dbf910d9f). Remeasure 7's copies (archive
remeasure7/bots-events.sqlite.gz) swung 76-87 times vs 92-109 in this slice's before wave and lost Killing Machine crits
(Obliterate crit 75-85% vs 82-95%): pull-to-pull variance in how long the bot is away from Nek'zali (Restless Amani at 54-56 s,
Echo of Jawae in the intermission, same target sequence), on a build whose damage was carried by the 10x Killing Streak haste.

## Open gaps (not fixed here)
- Frost talents with no effect in the pull: Gathering Storm 211805 (reference 40% uptime), Rune Mastery 374585 (31%), Frostreaper
  1230306 (Frost Strike stacks, 23%), Cryogenic Chamber 456370 (63%): no aura in our aura table (after/e17 own auras).
- Enduring Strength 377192 1.8/min vs 7.5; Icy Talons 11.4/min vs 24.4; Frostwyrm's Fury 2 casts vs 3.
- Reaper's Mark explosion and Obliterate per hit at 0.6-0.8 of the reference.
- 16-31 s out_of_range per pull walking to Echo of Jawae in the intermission (see roadmap item 1813, the same encounter's Echo chase).
