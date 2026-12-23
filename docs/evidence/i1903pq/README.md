# Creatures that strike members with the tank alive and near

Read on 24 recorded keys (20 with the Blood Death Knight) and the Blood players of Warcraft Logs 26968381 and 22980036. No key was run.

| cause | what the recordings show | change |
|---|---|---|
| the tank never struck it, or late | logs: first strike by Death and Decay 36 %, Blood Boil 29 %; tank first on 84 % of the creatures. Ours 72 %, and in 14 of 27 (healer threat) and 17 of 23 (no strike) runs on a creature it had not struck, the tank had left a global free or spent it on Marrowrend, Dancing Rune Weapon, Death Strike or Vampiric Strike first (`tables/tank-presses-before-the-strike.txt`) | `250_blood.dsl`: Blood Boil, Death and Decay and Death's Caress (`unstruck_enemy`, shooters first) before the short cooldowns at the stand; Death and Decay on the gather walk |
| a member over the tank | tank damage on a creature 1 to 5 s after its first strike is half the logs'; members strike 0.4 to 1.4 s behind the tank, logs 1.7 to 2.5 s | `BotAIAssist.cpp`: a worn effect's hit does not count as the tank's strike (`BotStandOpener::HoldsByStrike`); the wait stays 3 s |
| healer threat | the healer heals at the pull, creatures the tank has not struck turn on it | the tank rows above; no healer row |
| tank threat read 0 | 3 picks, each right after the Shroud of Concealment passage: 114018 laid 115834 again, the creature did not see the tank and its entry was offline | none: `BotPassageRules::EndsConcealment` is in the base, the 10 `no` keys have none |
| the struck member's answer | Feint, Evasion, Cloak of Shadows, Die by the Sword and Astral Shift are cast as often as in the logs. Vanish: the logs use it for a Shadowstrike, on a boss or in a pack; whether a creature struck the rogue before it was not read | none |

`tables/replay-before-after.txt` is an estimate: a run counts as removed when one of the new rows had its spell back, a rune and a global in time, or the
struck member's first damage falls in the longer wait. The recordings hold no creature positions, and nothing that follows from the change is modelled.

Per set, seconds a key before and left: mj 21.2 / 10.8 (6 keys), nb 18.7 / 9.5 (6), no 14.3 / 3.4 (8). The `no` keys already hold the end of the
Shroud of Concealment after the passage, which mj and nb do not.
