-- Light's Beacon 53651 had no spell phase, so Beacon of Light 53563 copied no heal: it procs when the heal lands. Which heals are copied is
-- the script's part (spell_pal_light_s_beacon), triggered ones included.
UPDATE `spell_proc` SET `SpellPhaseMask`=2, `AttributesMask`=2 WHERE `SpellId`=53651;
