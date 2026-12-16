# i1712bv: The Twin Fangs pre-pull pose and the Vile Flood orb ring

## Task 1 - pose (fixed)
Cause: the twins' spawns (z 464.553) stand 19.8 yd above the venom pool's floor (Map::GetHeight 444.761 under both spawns).
With gravity the client drops each twin to the floor and only the frills show. A temporary GM probe (since removed)
showed: SetDisableGravity alone does not move a unit already fallen; gravity off plus a position update raises both
twins upright (grav-disabled-up10); a position change with gravity on shows nothing new (lift-*).
Fix: world SQL 2026_12_15_29 sets CREATURE_STATIC_FLAG_FLOATING (0x20000000) on creature_template_difficulty of
257361/257368 (all 5 difficulties). Server z is unchanged. Stills after: after-prepull-650/628 (ba.jpg: before/after).
Candidates tried with no effect (sweep1-3 sheets): AIAnimKit 36843(loop ReadyUnarmed 25), 37933(224), 39004(51), 39007(26),
36538 Stone Breaker, 36541 Caustic Deluge, 36892 Vile Flood, 37746 Concentrated Spittle, 36682 Corrosive Spit,
36128, 36193, 36211, 36357, 37271, 37922 Ravenous Feast, 35371(41 SwimIdle), 35347(42), 36442(115), 37459(127),
18656(203), 37361(158); MovementAnimKit/MeleeAnimKit 36843; OneShot 36538; UNIT_FLAG_IN_COMBAT; SheathState 1;
UNIT_FLAG_CAN_SWIM; target field; SMSG_ATTACK_START; a GM pull. Partial: 37714 Sanguine Storm and 36787 Stir the Depths
(heads lift to the rim, anim 54/125). Submerge: 13024 (anim 201) and 35480 (loop 202) sink them.
DB2 chain (chain.py/allspells.txt in the archive): [DNT] Emerge Aura 1293913 plays anim 224 on cast; Submerge->Emerge
1290661 plays 201 then loops 202 (submerged).

## Task 2 - Vile Flood ring (not confirmed)
Vile Flood 1294293 (SpellXSpellVisual 518229 -> SpellVisual 181915): precast kit 265933 attaches SpellVisualEffectName
44777 (model 5550927) and 627459 (same) at attachment 347 on Vexhul; channel kit 265931 attaches 56000 (model 7948782);
effect 1 aura 395 areatrigger 42841. The script casts it with its 4 s cast at Surge, so the client is sent the visual.
Observed raids: i12 (flood5) shows Vexhul rising as a column in the centre pool through the cast and torrent but the head
(attachment) is above the frame; i15 (flood6, 47 yd) killed during the cast. Retail guide frames 442-463 s show the
torrent; no separate orb ring is distinguishable in them (s2.jpg, s3.jpg).
