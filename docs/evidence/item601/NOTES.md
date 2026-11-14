# item 601 - Verdant Embrace heal lands on the selection

Method: server-side reproduction, no client. Kath (Evoker, Preservation 1468, HasSpell(360995)=1) as a bot, X=Halsey (40 %), Y=Fanley (60 %).
A temporary console command `.bots tmp601 ve <caster> <target> <selection>` did SetSelection(Y) then a plain CastSpell(X, 360995). Removed before the final commit.
The command's cast alternates result=0 / result=91 (SPELL_FAILED_NOT_READY) for a reason not traced (cooldowns and the GCD were reset); the driver retried until result=0, three successful casts per arm.

## Arm A (baseline): heal on Y
```
TMP601 VE launch caster=Kath hit=Halsey sel=Player-1-0000000A
TMP601 VE arrival caster=Kath hit=Kath expl=null
TMP601 HealBySpell healer=Kath target=Fanley heal=3151 eff=681
```
(x3; Player-1-0000000A is Fanley, 00000009 is Halsey)

## Arm B (two hunks): heal on X
```
TMP601 VE launch caster=Kath hit=Halsey sel=Player-1-0000000A
TMP601 VE arrival caster=Kath hit=Kath expl=Halsey
TMP601 HealBySpell healer=Kath target=Halsey heal=3151 eff=1739
```
(x3, eff 1739/1739/1738)

## Arm B regressions
- self (`ve Kath Kath Fanley`): `VE launch caster=Kath hit=Kath sel=Player-1-0000000A`, `HealBySpell healer=Kath target=Kath heal=3340 eff=3340`
- selection == target (`ve Kath Halsey Halsey`): `VE arrival caster=Kath hit=Kath expl=Halsey`, `HealBySpell healer=Kath target=Halsey heal=3151 eff=1696`
- Kath's own rotation VE: NOT demonstrated; with Kath grouped with Halsey and both at 30 %, no VE launch line appeared in 90 s (the rotation rule needs party/combat context).

## Final clean build
observe check --since-boot final.check: 0 TMP601, 0 crash/assert, 0 DBErrors for 373514/396557.
