Item 1716 Devourer round 3 (slice i1716dw, base bots 64bbff94a8). Raid finder Nek'zali (3470), reference Qd8PDF6ZC7MtLWXG#22, Zalam 288.7 k/s.

Pulls (Server.log BotEncounterReport closed-kill lines; telemetry encounter N --players --ref Qd8PDF6ZC7MtLWXG#22 --stage):
- before, dv-x, encounter 1, 64bbff94a8: 190.6 s, 0 deaths. Zalamcx 153.0 k/s = 0.53 (before-x-enc1-ref-players.txt).
- wave 1 (posture ranged, e120542951), dv-p + dv-q concurrent: encounter 2 197.7 s, Zalamcp 167.4 k/s = 0.58;
  encounter 3 196.5 s, Zalamcq 146.1 k/s = 0.51 (w1-*-ref-players.txt, per-ability-wave1.txt).
- wave 2 (posture ranged + Reap/Cull wait for 4 souls, f554a66579), dv-p + dv-q concurrent: encounter 6 205.1 s,
  Zalamcp 153.1 k/s = 0.53; encounter 7 203.3 s, Zalamcq 152.5 k/s = 0.53 (w2-*-ref-players.txt, per-ability-wave2.txt).

Souls per Reap/Cull/Eradicate (Server.log "Devourer: <bot> <spell> gathers N of up to M souls"):
- before (melee posture, Zalamcx): 102 souls over 35 gathers (2.9), many 0 of up to 4.
- wave 2: Zalamcp 240/42 (5.7), Zalamcq 248/46 (5.4). The bot still walks into 142-146 fragments per pull
  ("walks into a soul fragment" lines): Pierce the Veil, Voidblade and Predator's Wake put it beside the boss.

Per hit, non-crit (scripts/cmp.py: reference = Warcraft Logs hitType 1 amount; ours = amount / (hits + 1.5 crits)):
target-side multiplier carried by the hit (scripts/taken.py: reference amount/unmitigatedAmount, ours DmgTaken takenMod)
is the largest shared gap: in Void Metamorphosis reference hits carry 1.23-1.33 (Devourer's Bite 12% per stack plus about
3%), ours 1.08-1.17; out of the form both about 1.03-1.07. Caster-side (dummy.stage on the Raider's Training Dummy,
scripts/dmgcalc.py over Logger.spells.dmgcalc lines) carries every talent modifier DB2 gives (mastery 1238855 with the
form's PointsIndex3/4 share on 1217607, Blind Focus doubled in the form, Soulshaper per soul).

Crit: Devastating Power stacks 3-7 at 35 Critical Strike each (.bots aura Zalamcp 1310414) against about 9 implied by the
reference's 36.6 applications/min x 15 s; PPM 20 (SpellProcsPerMinute 137, haste-scaled, its only mod row Coeff 0).
No DB2 crit-chance modifier reaches Consume/Devour (SpellEffect misc 7 class-mask scan: none in family 107).
